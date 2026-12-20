//! A [`Session`] owns one accepted span. Observe a material [`Section`], read
//! its curve and use the same handle to propose a change. Only acceptance
//! advances the revision. Competing proposals can be sampled side by side.
//!
//! Coordinates are world millimetres. Both parameters range over `[0, 1]`.
//! `u` runs from boundary A to B. Equal values of `v` on the two oriented
//! curves correspond by definition. Neither parameter measures arc length.
//! Curves supplied as targets are snapshots, including curves read elsewhere.

use std::fmt;
use std::mem::MaybeUninit;
use std::os::raw::c_int;
use std::sync::atomic::{AtomicU64, Ordering};

/// A position in world millimetres, or a vector when reading a displacement.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Point {
    pub x: f64,
    pub y: f64,
    pub z: f64,
}

/// Cubic Bézier controls in increasing parameter order.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Curve(pub [Point; 4]);

impl Curve {
    /// Represent a straight segment as a cubic. Use Boundary::Line to retain its kind.
    pub fn line(start: Point, end: Point) -> Self {
        // SAFETY: Both arguments and the result are plain C values.
        unsafe { ffi::ax_line(start, end) }
    }
}

/// The signed fraction of a turn specifies angular correspondence.
/// Full turns retain distinct material sides at the cut.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct CircularArc {
    pub centre: Point,
    pub normal: Point,
    pub start: Point,
    pub radius: f64,
    pub turns: f64,
    kind: u32,
}

impl CircularArc {
    /// Project the start hint into the plane and construct an orthonormal frame.
    pub fn new(centre: Point, radius: f64, normal: Point, hint: Point, turns: f64)
        -> Result<Self, Error>
    {
        // SAFETY: Success writes a complete frame with the arc tag.
        unsafe { output(|out| ffi::ax_arc(centre, radius, normal, hint, turns, out)) }
    }

    pub fn length(&self) -> f64 {
        self.radius * (std::f64::consts::TAU * self.turns.abs())
    }

    pub fn curvature(&self) -> f64 { self.radius.recip() }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub enum CylinderMode {
    /// Local responses may change the surface.
    Base = 1,
    /// Every retained decision must leave the result cylindrical.
    Required = 2,
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Cylinder {
    pub rim: CircularArc,
    /// Signed axial separation in millimetres, along the rim normal.
    pub height: f64,
    pub mode: CylinderMode,
    /// Identify v=1 with v=0 on an explicitly closed full turn.
    pub periodic: bool,
}

#[repr(C)]
#[derive(Debug)]
struct RawCylinder {
    height: f64,
    mode: u32,
    periodic: u32,
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Boundary {
    Cubic(Curve),
    Line(Point, Point),
    Arc(CircularArc),
}

impl Boundary {
    fn from_raw(c: Curve, form: CircularArc) -> Self {
        match form.kind {
            0 => Self::Cubic(c),
            1 => Self::Line(c.0[0], c.0[3]),
            2 => Self::Arc(form),
            _ => unreachable!("invalid native boundary"),
        }
    }

    fn raw(self) -> (Curve, CircularArc) {
        // SAFETY: The zero native form selects a cubic. All fields are numeric.
        let mut form: CircularArc = unsafe { std::mem::zeroed() };
        match self {
            Self::Cubic(c) => (c, form),
            Self::Line(a, b) => {
                form.kind = 1;
                (Curve::line(a, b), form)
            }
            Self::Arc(arc) => (Curve([form.centre; 4]), arc),
        }
    }
}

/// A harmonic minus its endpoint chord. Zero turns denotes an empty slot.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Bend {
    pub cosine: Point,
    pub sine: Point,
    pub turns: f64,
}

/// Whether section edits must preserve the edges at v = 0 and v = 1.
/// The two defining boundaries are always protected from section edits.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Sides {
    Free,
    /// Target endpoints must agree exactly with the corresponding base points.
    Locked,
}

/// The permitted extent of a section response in u. The selected station
/// must be strictly inside the interval. The engine checks both bounds.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Interval {
    pub left: f64,
    pub right: f64,
}

impl Interval {
    pub const FULL: Self = Self {
        left: 0.0,
        right: 1.0,
    };
}

/// What should survive a later change to either boundary.
#[repr(u32)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Mode {
    /// Continue to attain the requested section in world space.
    Keep = 1,
    /// Retain the displacement from the unmodified base at acceptance.
    Move = 2,
}

/// Grounds for a point decision. Source IDs belong to the design.
/// For a snapshot of this span, use its revision.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Origin {
    Design(u64),
    Snapshot(u64),
    Evidence(u64),
    Inference(u64),
    Assumption(u64),
}

#[repr(C)]
#[derive(Debug)]
struct RawOrigin {
    source: u64,
    kind: u32,
}

impl From<Origin> for RawOrigin {
    fn from(origin: Origin) -> Self {
        let (kind, source) = match origin {
            Origin::Design(id) => (0, id),
            Origin::Snapshot(id) => (1, id),
            Origin::Evidence(id) => (2, id),
            Origin::Inference(id) => (3, id),
            Origin::Assumption(id) => (4, id),
        };
        Self { source, kind }
    }
}

impl RawOrigin {
    fn origin(&self) -> Origin {
        match self.kind {
            0 => Origin::Design(self.source),
            1 => Origin::Snapshot(self.source),
            2 => Origin::Evidence(self.source),
            3 => Origin::Inference(self.source),
            4 => Origin::Assumption(self.source),
            _ => unreachable!("invalid native origin"),
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Completion {
    EqualInner,
    /// A periodic quintic with permission around the whole ring.
    Ring,
    /// A reversed interval crosses the seam on a periodic cylinder.
    Local(Interval),
}

#[repr(C)]
#[derive(Debug)]
struct Response {
    left: f64,
    right: f64,
    rule: u32,
}

impl From<Completion> for Response {
    fn from(completion: Completion) -> Self {
        match completion {
            Completion::EqualInner => Self { left: 0.0, right: 1.0, rule: 1 },
            Completion::Ring => Self { left: 0.0, right: 1.0, rule: 4 },
            Completion::Local(Interval { left, right }) => Self { left, right, rule: 2 },
        }
    }
}

/// The requested result at the observed station. Both modes take an absolute
/// target. The engine derives any displacement.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Target {
    Curve(Curve),
    /// Retain only this material point. The surrounding curve is provisional.
    Point { v: f64, point: Point, origin: Origin },
    /// Independent point with a second support interval along v.
    Local { v: f64, point: Point, origin: Origin, along: Interval },
    /// Place one point with `0 < v < 1` while preserving the section endpoints.
    /// Both interior controls move together. The resulting section supplies
    /// the target.
    Through { v: f64, point: Point },
}

impl From<Curve> for Target {
    fn from(curve: Curve) -> Self {
        Self::Curve(curve)
    }
}

/// One retained decision and its granted extent.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Retained {
    OnGuide {
        u: f64,
        v: f64,
        interval: Interval,
        anchor: Point,
        direction: Point,
        guide: u64,
        completion: Completion,
    },
    Point {
        u: f64,
        v: f64,
        interval: Interval,
        mode: Mode,
        /// World position for Keep, displacement from the base for Move.
        value: Point,
        origin: Origin,
        completion: Completion,
    },
    Keep {
        u: f64,
        interval: Interval,
        target: Curve,
    },
    Move {
        u: f64,
        interval: Interval,
        displacement: Curve,
    },
    /// Add each chord-relative bend to the polynomial displacement.
    AnalyticMove {
        u: f64,
        interval: Interval,
        polynomial: Curve,
        bends: [Bend; 2],
    },
}

/// A material station on a particular accepted revision. A fresh observation
/// is required after acceptance, even if the sampled curve is unchanged.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Section {
    id: u64,
    revision: u64,
    u: f64,
    state: u64,
}

impl Section {
    pub fn id(self) -> u64 {
        self.id
    }

    pub fn revision(self) -> u64 {
        self.revision
    }

    pub fn u(self) -> f64 {
        self.u
    }
}

#[repr(C)]
#[derive(Debug)]
struct Region {
    left: f64,
    station: f64,
    right: f64,
}

#[repr(C)]
#[derive(Debug)]
struct PointDecision {
    u: Region,
    v: f64,
    value: Point,
    origin: RawOrigin,
    mode: u32,
    response: Response,
    direction: Point,
}

#[repr(C)]
#[derive(Debug)]
struct Term {
    local: Region,
    delta: Point,
    knot: f64,
    value: Point,
    has_knot: u32,
    has_local: u32,
}

/// One point in a simultaneous proposal. Each position is an absolute target.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Placement {
    pub section: Section,
    pub v: f64,
    pub target: Point,
    pub interval: Interval,
    pub origin: Origin,
    pub completion: Completion,
    pub mode: Mode,
}

#[repr(C)]
struct RawPlacement {
    section: Section,
    v: f64,
    target: Point,
    left: f64,
    right: f64,
    origin: RawOrigin,
    response: Response,
    mode: u32,
}

impl From<Placement> for RawPlacement {
    fn from(p: Placement) -> Self {
        Self {
            section: p.section,
            v: p.v,
            target: p.target,
            left: p.interval.left,
            right: p.interval.right,
            origin: p.origin.into(),
            response: p.completion.into(),
            mode: p.mode as u32,
        }
    }
}

/// Continuous section snapshot, independent of subsequent revisions.
#[repr(C)]
#[derive(Debug)]
pub struct Profile {
    cubic: Curve,
    terms: [Term; 2],
    bends: [Bend; 4],
    periodic: u32,
}

impl Profile {
    pub fn point(&self, v: f64) -> Result<Point, Error> {
        // SAFETY: The native evaluator reads a complete snapshot.
        unsafe { output(|out| ffi::ax_evaluate(self, v, out)) }
    }

    pub fn cubic(&self) -> Option<Curve> {
        (self.bends[0].turns == 0.0 && self.terms.iter().all(|t| t.has_local == 0))
            .then_some(self.cubic)
    }

    pub fn is_periodic(&self) -> bool { self.periodic != 0 }

    pub fn bends(&self) -> impl Iterator<Item = Bend> + '_ {
        self.bends.iter().copied().filter(|b| b.turns != 0.0)
    }
}

/// Position in millimetres and tangents per unit of material coordinate.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Differential {
    pub position: Point,
    pub du: Point,
    pub dv: Point,
}

/// World displacement per millimetre of change in the selected radius.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct RadiusResponse {
    pub per_mm: Point,
    pub radius: f64,
}

/// Fixed undistorted source image. A zero guide ID means no segment.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Reference {
    pub image: u64,
    pub guide: u64,
    pub width: u32,
    pub height: u32,
    pub q: [[f64; 4]; 3],
    pub x0: f64,
    pub y0: f64,
    pub x1: f64,
    pub y1: f64,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Pixel {
    pub x: f64,
    pub y: f64,
    pub depth: f64,
}

impl Reference {
    /// Project a world point. Visibility remains unknown.
    pub fn project(&self, point: Point) -> Result<Pixel, Error> {
        // SAFETY: Success writes one pixel.
        unsafe { output(|out| ffi::ax_project(self, point, out)) }
    }
}

/// Read-only access shared by accepted geometry and proposal previews.
/// Only a [`Session`] can issue handles for editing.
#[repr(C)]
#[derive(Debug)]
pub struct Span {
    id: u64,
    revision: u64,
    a: Curve,
    b: Curve,
    region: Region,
    value: Curve,
    mode: u32,
    lock_sides: u32,
    points: [PointDecision; 2],
    reference: Reference,
    state: u64,
    forms: [CircularArc; 2],
    frozen: [Bend; 2],
    cylinder: RawCylinder,
}

impl Span {
    /// Process-local identity shared by every revision of this session.
    pub fn id(&self) -> u64 {
        self.id
    }

    /// For a preview this is the proposed next revision. Several alternatives
    /// can have the same number.
    pub fn revision(&self) -> u64 {
        self.revision
    }

    pub fn reference(&self) -> Option<Reference> {
        (self.reference.image != 0).then_some(self.reference)
    }

    /// The defining cylinder, including ownership of the shared radius.
    pub fn cylinder(&self) -> Option<Cylinder> {
        let mode = match self.cylinder.mode {
            0 => return None,
            1 => CylinderMode::Base,
            2 => CylinderMode::Required,
            _ => unreachable!("invalid native cylinder mode"),
        };
        Some(Cylinder {
            rim: self.forms[0], height: self.cylinder.height, mode,
            periodic: self.cylinder.periodic != 0,
        })
    }

    /// Boundary snapshots. Use cylinder() to preserve a shared definition.
    pub fn boundaries(&self) -> (Boundary, Boundary) {
        // SAFETY: A valid span and the index of the opposite rim.
        let b = unsafe { ffi::ax_boundary_form(self, 1) };
        (Boundary::from_raw(self.a, self.forms[0]), Boundary::from_raw(self.b, b))
    }

    pub fn sides(&self) -> Sides {
        if self.lock_sides == 0 {
            Sides::Free
        } else {
            Sides::Locked
        }
    }

    /// All decisions in canonical material order, with the whole section first.
    pub fn decisions(&self) -> impl Iterator<Item = Retained> + '_ {
        let points = self.points.iter().filter(|p| p.mode != 0).map(|p| {
            let u = p.u.station;
            let v = p.v;
            let interval = Interval { left: p.u.left, right: p.u.right };
            let completion = match p.response.rule {
                1 => Completion::EqualInner,
                4 => Completion::Ring,
                2 => Completion::Local(Interval {
                    left: p.response.left,
                    right: p.response.right,
                }),
                _ => unreachable!("invalid native completion"),
            };
            if p.mode == 3 {
                Retained::OnGuide {
                    u, v, interval, completion, anchor: p.value,
                    direction: p.direction, guide: p.origin.source,
                }
            } else {
                Retained::Point {
                    u, v, interval, completion, value: p.value, origin: p.origin.origin(),
                    mode: match p.mode {
                        1 => Mode::Keep,
                        2 => Mode::Move,
                        _ => unreachable!("invalid native point mode"),
                    },
                }
            }
        });
        self.retained().into_iter().chain(points)
    }

    /// The retained whole section, if any. Use decisions() to include points.
    pub fn retained(&self) -> Option<Retained> {
        let u = self.region.station;
        let interval = Interval {
            left: self.region.left,
            right: self.region.right,
        };
        match self.mode {
            0 => None,
            m if m == Mode::Keep as u32 => Some(Retained::Keep {
                u,
                interval,
                target: self.value,
            }),
            m if m == Mode::Move as u32 && self.frozen.iter().any(|b| b.turns != 0.0) =>
                Some(Retained::AnalyticMove {
                    u, interval, polynomial: self.value, bends: self.frozen,
                }),
            m if m == Mode::Move as u32 => Some(Retained::Move {
                u,
                interval,
                displacement: self.value,
            }),
            _ => unreachable!("invalid native span mode"),
        }
    }

    pub fn point(&self, u: f64, v: f64) -> Result<Point, Error> {
        // SAFETY: The span is live and immutable. Success writes one point.
        unsafe { output(|out| ffi::ax_point(self, u, v, out)) }
    }

    /// Evaluate both analytic tangents on the observed revision.
    pub fn differential(&self, section: Section, v: f64) -> Result<Differential, Error> {
        // SAFETY: C checks the handle and initializes one complete differential.
        unsafe { output(|out| ffi::ax_differential(self, section, v, out)) }
    }

    /// Unit direction of du cross dv. Pass this snapshot to Session::align
    /// to keep the direction fixed as the surface changes.
    pub fn normal(&self, section: Section, v: f64) -> Result<Point, Error> {
        // SAFETY: C checks the handle and writes one vector on success.
        unsafe { output(|out| ffi::ax_normal(self, section, v, out)) }
    }

    /// Evaluate this section continuously, including local responses.
    pub fn profile(&self, u: f64) -> Result<Profile, Error> {
        let section = self.observe(u)?;
        // SAFETY: Success writes one snapshot with no references.
        unsafe { output(|out| ffi::ax_profile(self, section, out)) }
    }

    /// Return the exact cubic or Error::NonCubic for a section with local or harmonic terms.
    pub fn section(&self, u: f64) -> Result<Curve, Error> {
        self.read(self.observe(u)?)
    }

    fn observe(&self, u: f64) -> Result<Section, Error> {
        // SAFETY: Success writes one handle with no borrowed data.
        unsafe { output(|out| ffi::ax_observe(self, u, out)) }
    }

    fn read(&self, section: Section) -> Result<Curve, Error> {
        // SAFETY: C checks the handle before writing one complete curve.
        unsafe { output(|out| ffi::ax_read(self, section, out)) }
    }
}

/// A point contribution in material coordinates, including its response.
#[derive(Clone, Copy, Debug)]
pub struct PointGoal {
    pub u: f64,
    pub v: f64,
    pub interval: Interval,
    pub completion: Completion,
    pub value: Goal,
}

#[derive(Clone, Copy, Debug)]
pub enum Goal {
    Position { mode: Mode, target: Point, origin: Origin },
    Guide { anchor: Point, direction: Point },
}

#[repr(C)]
struct RawGoal {
    u: Region,
    v: f64,
    target: Point,
    origin: RawOrigin,
    response: Response,
    direction: Point,
    mode: u32,
}

#[repr(C)]
struct RawContribution {
    id: u64,
    source_state: u64,
    boundaries: u32,
    lock_sides: u32,
    a: Curve,
    b: Curve,
    reference: Reference,
    section: Region,
    target: Curve,
    mode: u32,
    count: u32,
    points: [RawGoal; 2],
    forms: [CircularArc; 2],
    cylinder: RawCylinder,
}

/// Partial facts. A new design needs boundaries before it has a preview.
#[derive(Clone, Debug)]
pub struct Contribution {
    source: Option<(u64, u64)>,
    sides: Sides,
    /// Supply at most one of boundaries, definitions and cylinder.
    pub boundaries: Option<(Curve, Curve)>,
    pub definitions: Option<(Boundary, Boundary)>,
    pub cylinder: Option<Cylinder>,
    pub reference: Option<Reference>,
    pub section: Option<(f64, Interval, Mode, Curve)>,
    pub points: Vec<PointGoal>,
}

impl Contribution {
    pub fn new(sides: Sides) -> Self {
        Self {
            source: None, sides, boundaries: None, definitions: None, reference: None,
            cylinder: None, section: None, points: Vec::new(),
        }
    }

    fn raw(&self, id: u64) -> Result<RawContribution, Error> {
        if self.points.len() > 2 { return Err(Error::Occupied); }
        // SAFETY: All native fields are integers or floats. Zero denotes absence.
        let mut c: RawContribution = unsafe { std::mem::zeroed() };
        c.id = id;
        c.source_state = self.source.map_or(0, |(_, state)| state);
        c.lock_sides = (self.sides == Sides::Locked) as u32;
        if let Some(cylinder) = self.cylinder {
            if self.definitions.is_some() || self.boundaries.is_some() {
                return Err(Error::Invalid);
            }
            c.boundaries = 1;
            c.forms[0] = cylinder.rim;
            c.cylinder = RawCylinder {
                height: cylinder.height, mode: cylinder.mode as u32,
                periodic: cylinder.periodic as u32,
            };
        } else if let Some((a, b)) = self.definitions {
            if self.boundaries.is_some() { return Err(Error::Invalid); }
            c.boundaries = 1;
            (c.a, c.forms[0]) = a.raw();
            (c.b, c.forms[1]) = b.raw();
        } else if let Some((a, b)) = self.boundaries {
            c.boundaries = 1;
            c.a = a;
            c.b = b;
        }
        if let Some(r) = self.reference {
            if r.image == 0 { return Err(Error::NoCamera); }
            c.reference = r;
        }
        if let Some((station, Interval { left, right }, mode, target)) = self.section {
            c.section = Region { left, station, right };
            c.mode = mode as u32;
            c.target = target;
        }
        for (row, goal) in c.points.iter_mut().zip(&self.points) {
            let Interval { left, right } = goal.interval;
            row.u = Region { left, station: goal.u, right };
            row.v = goal.v;
            row.response = goal.completion.into();
            match goal.value {
                Goal::Position { mode, target, origin } => {
                    row.mode = mode as u32;
                    row.target = target;
                    row.origin = origin.into();
                }
                Goal::Guide { anchor, direction } => {
                    row.mode = 3;
                    row.target = anchor;
                    row.direction = direction;
                }
            }
        }
        c.count = self.points.len() as u32;
        Ok(c)
    }

    pub fn create(&self) -> Result<Creation, Error> {
        if self.source.is_some() { return Err(Error::Stale); }
        let raw = self.raw(next_id()?)?;
        // SAFETY: Null explicitly selects creation. Success initializes the proposal.
        unsafe { output(|out| ffi::ax_contribute(std::ptr::null(), &raw, out)).map(Creation) }
    }
}

#[derive(Debug)]
#[must_use]
pub struct Creation(Proposal);

impl Creation {
    pub fn preview(&self) -> &Span { self.0.preview() }
    pub fn id(&self) -> u64 { self.0.id() }
    pub fn accept(self) -> Result<Session, Error> {
        let proposal = self.0;
        // SAFETY: The zero span represents an empty destination for creation.
        let mut current: Span = unsafe { std::mem::zeroed() };
        check(unsafe { ffi::ax_accept(&mut current, &proposal) })?;
        Ok(Session { current })
    }
}

/// Select the observed value, its response, or its continuing meaning.
#[derive(Clone, Copy, Debug)]
pub enum Selection {
    Position(f64),
    Offset(f64),
    SectionPosition,
    SectionOffset,
    Completion(f64),
    PointDecision(f64),
    SectionDecision,
}

/// An independent candidate. Dropping it leaves the session untouched.
#[repr(C)]
#[derive(Debug)]
#[must_use = "a proposal changes the span only when accepted"]
pub struct Proposal {
    before: Span,
    after: Span,
}

impl Proposal {
    /// Distinct even for proposals with the same prospective revision.
    pub fn id(&self) -> u64 {
        self.after.state
    }

    /// The resulting handle can only be read against this preview.
    pub fn observe(&self, u: f64) -> Result<Section, Error> {
        self.after.observe(u)
    }

    pub fn before(&self) -> &Span {
        &self.before
    }

    pub fn preview(&self) -> &Span {
        &self.after
    }
}

/// Owns the sole accepted state for one span. Proposals and section handles
/// are values, so callers may retain alternatives across edits.
#[derive(Debug)]
pub struct Session {
    current: Span,
}

fn next_id() -> Result<u64, Error> {
    static NEXT_ID: AtomicU64 = AtomicU64::new(1);
    NEXT_ID.fetch_update(Ordering::Relaxed, Ordering::Relaxed, |id| id.checked_add(1))
        .map_err(|_| Error::Exhausted)
}

impl Session {
    pub fn contribution(&self) -> Contribution {
        let mut draft = Contribution::new(Sides::Free);
        draft.source = Some((self.current.id, self.current.state));
        draft
    }

    pub fn contribute(&self, draft: &Contribution) -> Result<Proposal, Error> {
        if draft.source != Some((self.current.id, self.current.state)) {
            return Err(Error::Stale);
        }
        let raw = draft.raw(self.current.id)?;
        // SAFETY: The inputs are live and immutable, with a separate output.
        unsafe { output(|out| ffi::ax_contribute(&self.current, &raw, out)) }
    }

    /// Join corresponding points of two oriented boundaries by straight lines.
    /// The first accepted revision is 1.
    pub fn new(a: Curve, b: Curve, sides: Sides) -> Result<Self, Error> {
        let id = next_id()?;
        let locked = (sides == Sides::Locked) as c_int;
        // SAFETY: C receives owned boundary values and initializes a full span
        // on success. No pointers survive the call.
        let current = unsafe { output(|out| ffi::ax_create(id, a, b, locked, out))? };
        Ok(Self { current })
    }

    /// Supply the boundaries and the first section together. Uses the same
    /// acceptance path as a later edit and returns revision 2 on success.
    pub fn with_target(
        a: Curve,
        b: Curve,
        sides: Sides,
        u: f64,
        mode: Mode,
        target: impl Into<Target>,
        interval: Interval,
    ) -> Result<Self, Error> {
        let mut session = Self::new(a, b, sides)?;
        let proposal = session.propose(session.observe(u)?, mode, target, interval)?;
        session.accept(proposal)?;
        Ok(session)
    }

    pub fn current(&self) -> &Span {
        &self.current
    }

    /// Observe either rim or an interior section of the accepted span.
    pub fn observe(&self, u: f64) -> Result<Section, Error> {
        self.current.observe(u)
    }

    /// Return the current whole curve, rejecting stale and foreign handles.
    pub fn read(&self, section: Section) -> Result<Curve, Error> {
        self.current.read(section)
    }

    /// Add a decision or revise the same material property. Both point
    /// decisions and a whole section at a different station may coexist.
    pub fn propose(
        &self,
        section: Section,
        mode: Mode,
        target: impl Into<Target>,
        interval: Interval,
    ) -> Result<Proposal, Error> {
        let mode = mode as u32;
        let Interval { left, right } = interval;
        let target = target.into();
        // SAFETY: The routines validate the handle against the immutable
        // span and initialize both proposal snapshots on success.
        unsafe {
            output(|out| match target {
                Target::Curve(curve) => {
                    ffi::ax_target(&self.current, section, mode, curve, left, right, out)
                }
                Target::Point { v, point, origin } => ffi::ax_place(
                    &self.current, section, mode, v, point, left, right, origin.into(), out,
                ),
                Target::Local { v, point, origin, along } => ffi::ax_place_with(
                    &self.current, section, mode, v, point, left, right, origin.into(),
                    Completion::Local(along).into(), out,
                ),
                Target::Through { v, point } => {
                    ffi::ax_through(&self.current, section, mode, v, point, left, right, out)
                }
            })
        }
    }

    /// Both handles refer to the current accepted revision.
    pub fn propose_pair(&self, pair: [Placement; 2]) -> Result<Proposal, Error> {
        let values = pair.map(RawPlacement::from);
        // SAFETY: Both placement records are live until the native call returns.
        unsafe { output(|out| ffi::ax_place_pair(&self.current, values.as_ptr(), out)) }
    }

    /// Revise just the point response, preserving its value and origin.
    pub fn complete(
        &self,
        section: Section,
        interval: Interval,
        completion: Completion,
    ) -> Result<Proposal, Error> {
        // SAFETY: The current span is immutable and the proposal is separate.
        unsafe {
            output(|out| ffi::ax_complete(
                &self.current, section, interval.left, interval.right, completion.into(), out,
            ))
        }
    }

    /// Revise one response even when both points share a station.
    pub fn complete_at(
        &self, section: Section, v: f64, interval: Interval, completion: Completion,
    ) -> Result<Proposal, Error> {
        // SAFETY: Success writes one independent proposal.
        unsafe {
            output(|out| ffi::ax_complete_at(
                &self.current, section, v, interval.left, interval.right, completion.into(), out,
            ))
        }
    }

    /// Propose the fixed view and optional guide together.
    pub fn reference(&self, reference: Reference) -> Result<Proposal, Error> {
        // SAFETY: Success writes a complete independent proposal.
        unsafe { output(|out| ffi::ax_reference(&self.current, reference, out)) }
    }

    /// Bind one point to a projection condition. Rebinding moves an existing
    /// correspondence to a previously uncommitted point. Visibility is unknown.
    pub fn align(
        &self, section: Section, v: f64, direction: Point, interval: Interval,
        completion: Completion, rebind: bool,
    ) -> Result<Proposal, Error> {
        // SAFETY: Native code validates the handle and writes an independent proposal.
        unsafe {
            output(|out| ffi::ax_align(
                &self.current, section, v, direction, interval.left, interval.right,
                completion.into(), rebind as c_int, out,
            ))
        }
    }

    /// Bind one point and keep another from the same observation revision.
    pub fn align_holding(
        &self, section: Section, v: f64, direction: Point, interval: Interval,
        completion: Completion, held: (Section, f64),
    ) -> Result<Proposal, Error> {
        // SAFETY: Both handles are values and success writes one proposal.
        unsafe {
            output(|out| ffi::ax_align_holding(
                &self.current, section, v, direction, interval.left, interval.right,
                completion.into(), held.0, held.1, out,
            ))
        }
    }

    /// Change a shared cylinder radius or one independent arc radius.
    pub fn radius(&self, observed: Section, radius: f64) -> Result<Proposal, Error> {
        // SAFETY: The handle is checked against the live span before writing.
        unsafe { output(|out| ffi::ax_radius(&self.current, observed, radius, out)) }
    }

    /// Select any cylinder observation or one independent arc as owner.
    pub fn radius_response(&self, point: Section, v: f64, owner: Section)
        -> Result<RadiusResponse, Error>
    {
        // SAFETY: Both handles are checked against the live span.
        unsafe { output(|out| ffi::ax_radius_response(&self.current, point, v, owner, out)) }
    }

    /// Fit one radius to the current guide once, without installing a point goal.
    pub fn fit_radius(&self, point: Section, v: f64, owner: Section)
        -> Result<Proposal, Error>
    {
        // SAFETY: Success writes one independent proposal.
        unsafe { output(|out| ffi::ax_fit_radius(&self.current, point, v, owner, out)) }
    }

    /// Keep the first rim fixed and change the signed axial separation.
    pub fn height(&self, observed: Section, height: f64) -> Result<Proposal, Error> {
        // SAFETY: The native call validates the observation and writes one proposal.
        unsafe { output(|out| ffi::ax_height(&self.current, observed, height, out)) }
    }

    pub fn cylinder_mode(&self, observed: Section, mode: CylinderMode) -> Result<Proposal, Error> {
        // SAFETY: Only a checked mode and a revision-bound observation are passed.
        unsafe { output(|out| ffi::ax_cylinder_mode(&self.current, observed, mode as u32, out)) }
    }

    /// Preview new boundaries under the current keep or move decision.
    pub fn replace_boundaries(&self, a: Curve, b: Curve) -> Result<Proposal, Error> {
        // SAFETY: Success writes one proposal separate from the live span.
        unsafe { output(|out| ffi::ax_boundaries(&self.current, a, b, out)) }
    }

    /// Select a point with Some(v) or the whole section with None.
    pub fn release_at(&self, section: Section, v: Option<f64>) -> Result<Proposal, Error> {
        // SAFETY: Success writes one independent proposal.
        unsafe {
            output(|out| match v {
                Some(v) => ffi::ax_release_point(&self.current, section, v, out),
                None => ffi::ax_release_section(&self.current, section, out),
            })
        }
    }

    /// Remove a sole decision. Multiple decisions require release_at().
    /// Returns [`Error::Invalid`] when there is no active decision.
    pub fn release(&self) -> Result<Proposal, Error> {
        // SAFETY: Success writes one proposal separate from the live span.
        unsafe { output(|out| ffi::ax_release(&self.current, out)) }
    }

    /// Re-evaluate one property of an alternative on the current accepted span.
    pub fn adopt(
        &self, alternative: &Proposal, section: Section, selection: Selection, replace: bool,
    ) -> Result<Proposal, Error> {
        let (property, v) = match selection {
            Selection::Position(v) => (0, v),
            Selection::Offset(v) => (1, v),
            Selection::SectionPosition => (2, 0.0),
            Selection::SectionOffset => (3, 0.0),
            Selection::Completion(v) => (4, v),
            Selection::PointDecision(v) => (5, v),
            Selection::SectionDecision => (6, 0.0),
        };
        // SAFETY: The alternative and accepted span are immutable and disjoint from out.
        unsafe {
            output(|out| ffi::ax_adopt(
                &self.current, alternative, section, v, property, replace as c_int, out,
            ))
        }
    }

    /// Commit only if the proposal still belongs to the accepted state.
    /// Returns the new revision. Errors leave the session unchanged.
    pub fn accept(&mut self, proposal: Proposal) -> Result<u64, Error> {
        // SAFETY: Exclusive access to the accepted span. The proposal owns
        // disjoint storage and C retains neither pointer.
        check(unsafe { ffi::ax_accept(&mut self.current, &proposal) })?;
        Ok(self.current.revision)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[non_exhaustive]
pub enum Error {
    Invalid,
    Stale,
    Protected,
    Occupied,
    Numeric,
    Exhausted,
    NonCubic,
    Overlap,
    Ambiguous,
    Redundant,
    Conflict,
    NoCamera,
    Behind,
    NoGuide,
    Parallel,
    Outside,
    Bound,
    Incomplete,
    Replace,
    Dependency,
    Cylindrical,
    NoEffect,
    Unknown(c_int),
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Invalid => "invalid definition, parameter, interval or operation",
            Self::Stale => "the reference or proposal belongs to another span or revision",
            Self::Protected => "the change conflicts with a protected boundary or endpoint",
            Self::Occupied => "this evaluator supports two points and one section",
            Self::Numeric => "numeric range or conditioning limit",
            Self::Exhausted => "the span identity or revision space is exhausted",
            Self::NonCubic => "use a continuous profile for this section",
            Self::Overlap => "independent points on a retained section are unsupported",
            Self::Ambiguous => "select the retained property to change",
            Self::Redundant => "the same point decision was supplied twice",
            Self::Conflict => "two different positions requested for the same point",
            Self::NoCamera => "a calibrated image is required",
            Self::Behind => "non-positive projected depth",
            Self::NoGuide => "a marked image segment is required",
            Self::Parallel => "direction parallel to the guide plane",
            Self::Outside => "intersection beyond the finite guide",
            Self::Bound => "guide already bound",
            Self::Incomplete => "creation needs both oriented boundaries",
            Self::Replace => "explicit replacement required",
            Self::Dependency => "the selected relationship needs its original camera and guide",
            Self::Cylindrical => "the result must stay cylindrical. Edit the dimensions or cylinder mode",
            Self::NoEffect => "changing this radius cannot move the selected point",
            Self::Unknown(code) => return write!(f, "unknown native status {code}"),
        })
    }
}

impl std::error::Error for Error {}

fn check(status: c_int) -> Result<(), Error> {
    Err(match status {
        0 => return Ok(()),
        1 => Error::Invalid,
        2 => Error::Stale,
        3 => Error::Protected,
        4 => Error::Occupied,
        5 => Error::Numeric,
        6 => Error::Exhausted,
        7 => Error::NonCubic,
        8 => Error::Overlap,
        9 => Error::Ambiguous,
        10 => Error::Redundant,
        11 => Error::Conflict,
        12 => Error::NoCamera,
        13 => Error::Behind,
        14 => Error::NoGuide,
        15 => Error::Parallel,
        16 => Error::Outside,
        17 => Error::Bound,
        18 => Error::Incomplete,
        19 => Error::Replace,
        20 => Error::Dependency,
        21 => Error::Cylindrical,
        22 => Error::NoEffect,
        code => Error::Unknown(code),
    })
}

/// # Safety
/// The call must initialize one complete T when it returns AX_OK, write only
/// inside the output slot and retain no pointer. Only plain C values cross
/// this interface, so a failed call requires no cleanup.
unsafe fn output<T>(call: impl FnOnce(*mut T) -> c_int) -> Result<T, Error> {
    let mut slot = MaybeUninit::uninit();
    check(call(slot.as_mut_ptr()))?;
    // SAFETY: The caller guarantees initialization on success.
    Ok(unsafe { slot.assume_init() })
}

// Mirrors include/axiom.h. C output fields use integer tags, never Rust enums.
mod ffi {
    use super::{
        c_int, CircularArc, Curve, Pixel, Point, Profile, Proposal, RawContribution, RawOrigin, RawPlacement, Reference,
        Differential, RadiusResponse, Response, Section, Span,
    };

    extern "C" {
        pub fn ax_contribute(
            span: *const Span, input: *const RawContribution, out: *mut Proposal,
        ) -> c_int;
        pub fn ax_reference(span: *const Span, reference: Reference, out: *mut Proposal) -> c_int;
        pub fn ax_project(reference: *const Reference, point: Point, out: *mut Pixel) -> c_int;
        pub fn ax_arc(centre: Point, radius: f64, normal: Point, hint: Point,
                      turns: f64, out: *mut CircularArc) -> c_int;
        pub fn ax_boundary_form(span: *const Span, index: std::os::raw::c_uint) -> CircularArc;
        pub fn ax_radius(span: *const Span, observed: Section, radius: f64,
                         out: *mut Proposal) -> c_int;
        pub fn ax_radius_response(span: *const Span, point: Section, v: f64,
                                  owner: Section, out: *mut RadiusResponse) -> c_int;
        pub fn ax_fit_radius(span: *const Span, point: Section, v: f64,
                             owner: Section, out: *mut Proposal) -> c_int;
        pub fn ax_height(span: *const Span, observed: Section, height: f64,
                         out: *mut Proposal) -> c_int;
        pub fn ax_cylinder_mode(span: *const Span, observed: Section, mode: u32,
                                out: *mut Proposal) -> c_int;
        pub fn ax_line(start: Point, end: Point) -> Curve;
        pub fn ax_create(id: u64, a: Curve, b: Curve, locked: c_int, out: *mut Span) -> c_int;
        pub fn ax_observe(span: *const Span, u: f64, out: *mut Section) -> c_int;
        pub fn ax_profile(span: *const Span, section: Section, out: *mut Profile) -> c_int;
        pub fn ax_evaluate(profile: *const Profile, v: f64, out: *mut Point) -> c_int;
        pub fn ax_read(span: *const Span, section: Section, out: *mut Curve) -> c_int;
        pub fn ax_point(span: *const Span, u: f64, v: f64, out: *mut Point) -> c_int;
        pub fn ax_differential(span: *const Span, section: Section, v: f64,
                               out: *mut Differential) -> c_int;
        pub fn ax_normal(span: *const Span, section: Section, v: f64, out: *mut Point) -> c_int;
        pub fn ax_target(
            span: *const Span,
            section: Section,
            mode: u32,
            target: Curve,
            left: f64,
            right: f64,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_align(
            span: *const Span, section: Section, v: f64, direction: Point,
            left: f64, right: f64, response: Response, rebind: c_int, out: *mut Proposal,
        ) -> c_int;
        pub fn ax_align_holding(
            span: *const Span, section: Section, v: f64, direction: Point,
            left: f64, right: f64, response: Response, held: Section, held_v: f64,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_place(
            span: *const Span,
            section: Section,
            mode: u32,
            v: f64,
            target: Point,
            left: f64,
            right: f64,
            origin: RawOrigin,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_place_with(
            span: *const Span,
            section: Section,
            mode: u32,
            v: f64,
            target: Point,
            left: f64,
            right: f64,
            origin: RawOrigin,
            response: Response,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_place_pair(
            span: *const Span, pair: *const RawPlacement, out: *mut Proposal,
        ) -> c_int;
        pub fn ax_complete(
            span: *const Span,
            section: Section,
            left: f64,
            right: f64,
            response: Response,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_complete_at(
            span: *const Span,
            section: Section,
            v: f64,
            left: f64,
            right: f64,
            response: Response,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_through(
            span: *const Span,
            section: Section,
            mode: u32,
            v: f64,
            target: Point,
            left: f64,
            right: f64,
            out: *mut Proposal,
        ) -> c_int;
        pub fn ax_boundaries(span: *const Span, a: Curve, b: Curve, out: *mut Proposal) -> c_int;
        pub fn ax_release_section(span: *const Span, section: Section, out: *mut Proposal) -> c_int;
        pub fn ax_release_point(
            span: *const Span, section: Section, v: f64, out: *mut Proposal,
        ) -> c_int;
        pub fn ax_release(span: *const Span, out: *mut Proposal) -> c_int;
        pub fn ax_adopt(
            span: *const Span, alternative: *const Proposal, section: Section, v: f64,
            property: u32, replace: c_int, out: *mut Proposal,
        ) -> c_int;
        pub fn ax_accept(span: *mut Span, proposal: *const Proposal) -> c_int;
    }
}
