#include "design.h"
#include "state.h"
#include "vector.h"
#include <float.h>
#include <stdlib.h>

enum Change { ADD, POSE, RADIUS, HEIGHT, LOCAL };

/* Overlay one changed owner. Only ADD can introduce both kinds at once.
   No pointer into the accepted arrays survives in an edit. */
struct AxDesignEdit {
    uint64_t source, state;
    enum Change change;
    AxOccurrence occurrence;
    int has_definition;
    AxSpan definition[];
};

AxPose ax_identity_pose(void) {
    return (AxPose){{1,0,0}, {0,1,0}, {0,0,1}, {0,0,0}};
}

static AxPoint rotate(AxPose pose, AxPoint v) {
    return ax_add(ax_add(ax_mul(pose.x,v.x), ax_mul(pose.y,v.y)), ax_mul(pose.z,v.z));
}

AxPoint ax_pose_point(AxPose pose, AxPoint p) {
    return ax_add(rotate(pose,p), pose.translation);
}

static double dot(AxPoint a, AxPoint b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

static int rigid(AxPose pose) {
    AxPoint a = pose.x, b = pose.y, c = pose.z;
    AxPoint cross = {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    const double eps = 32*DBL_EPSILON;
    return ax_finite(pose.translation) &&
           fabs(dot(a,a)-1) <= eps && fabs(dot(b,b)-1) <= eps &&
           fabs(dot(c,c)-1) <= eps && fabs(dot(a,b)) <= eps &&
           fabs(dot(b,c)) <= eps && fabs(dot(c,a)) <= eps && dot(cross,c) > 0;
}

static int same_vector(AxPoint a, AxPoint b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

static int same_pose(AxPose a, AxPose b) {
    return same_vector(a.x,b.x) && same_vector(a.y,b.y) &&
           same_vector(a.z,b.z) && same_vector(a.translation,b.translation);
}

int ax_design_create(uint64_t id, AxDesign **out) {
    if (!id || !out) return AX_INVALID;
    AxDesign *d = calloc(1,sizeof *d);
    if (!d) return AX_MEMORY;
    d->info.id = id;
    d->info.revision = 1;
    int status = ax_new_state(&d->info.state,0);
    if (status == AX_OK) *out = d;
    else free(d);
    return status;
}

void ax_design_free(AxDesign *d) {
    if (!d) return;
    free(d->definitions);
    free(d->occurrences);
    free(d);
}

void ax_edit_free(AxDesignEdit *edit) {
    free(edit);
}

int ax_design_info(AxScene scene, AxDesignInfo *out) {
    if (!scene.design || !out) return AX_INVALID;
    AxDesignInfo info = scene.design->info;
    const AxDesignEdit *e = scene.edit;
    if (e) {
        if (e->source != info.state) return AX_STALE;
        info.state = e->state;
        ++info.revision;
        if (e->change == ADD) {
            ++info.occurrences;
            if (e->has_definition) ++info.definitions;
        }
    }
    *out = info;
    return AX_OK;
}

static size_t definition_index(const AxDesign *d, uint64_t id) {
    size_t i = 0;
    while (i < d->info.definitions && d->definitions[i].id != id) ++i;
    return i;
}

static size_t occurrence_index(const AxDesign *d, uint64_t id) {
    size_t i = 0;
    while (i < d->info.occurrences && d->occurrences[i].id != id) ++i;
    return i;
}

static const AxSpan *definition(AxScene scene, uint64_t id) {
    if (scene.edit && scene.edit->has_definition && scene.edit->definition->id == id)
        return scene.edit->definition;
    size_t i = definition_index(scene.design,id);
    return i < scene.design->info.definitions ? &scene.design->definitions[i] : NULL;
}

static const AxOccurrence *occurrence(AxScene scene, uint64_t id) {
    if (scene.edit && id && scene.edit->occurrence.id == id) return &scene.edit->occurrence;
    size_t i = occurrence_index(scene.design,id);
    return i < scene.design->info.occurrences ? &scene.design->occurrences[i] : NULL;
}

int ax_design_definition(AxScene scene, uint64_t id, AxSpan *out) {
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    const AxSpan *s = definition(scene,id);
    if (!s || !out) return AX_INVALID;
    *out = *s;
    return AX_OK;
}

static double radius(const AxSpan *s, const AxOccurrence *o) {
    return o->has_radius ? o->radius : s->forms[0].radius;
}

static uint32_t effects(const AxDesign *d, const AxDesignEdit *e, const AxOccurrence *old) {
    const AxOccurrence *next = &e->occurrence;
    if (e->change == ADD) return 0;
    if (e->change == POSE)
        return old->id == next->id && !same_pose(old->pose,next->pose) ? AX_PLACEMENT_CHANGED : 0;
    if (e->change == LOCAL) {
        if (old->id != next->id) return 0;
        const AxSpan *s = definition((AxScene){d,NULL},old->definition);
        uint32_t bits = old->has_radius != next->has_radius ? AX_OWNER_CHANGED : 0;
        if (old->origin.kind != next->origin.kind || old->origin.source != next->origin.source)
            bits |= AX_ORIGIN_CHANGED;
        if (radius(s,old) != radius(s,next)) bits |= AX_SHAPE_CHANGED;
        return bits;
    }
    if (old->definition != e->definition->id) return 0;
    if (e->change == RADIUS && old->has_radius) return AX_RADIUS_MASKED;
    const AxSpan *s = definition((AxScene){d,NULL},old->definition);
    return s->forms[0].radius != e->definition->forms[0].radius ||
           s->cylinder.height != e->definition->cylinder.height ? AX_SHAPE_CHANGED : 0;
}

int ax_design_occurrence(AxScene scene, size_t index, AxOccurrence *out, uint32_t *impact) {
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    if (!out || index >= info.occurrences) return AX_INVALID;
    const AxDesignEdit *e = scene.edit;
    if (index == scene.design->info.occurrences) {
        *out = e->occurrence;
        if (impact) *impact = AX_ADDED;
    } else {
        const AxOccurrence *old = &scene.design->occurrences[index];
        *out = e && e->occurrence.id == old->id ? e->occurrence : *old;
        if (impact) *impact = e ? effects(scene.design,e,old) : 0;
    }
    return AX_OK;
}

/* The exception changes the defining input before any residual, frozen
   displacement or projection condition is evaluated. Scratch never escapes. */
static void local_shape(const AxSpan *s, const AxOccurrence *o, AxSpan *out) {
    *out = *s;
    if (o->has_radius) out->forms[0].radius = o->radius;
}

static const AxSpan *effective(const AxSpan *s, const AxOccurrence *o, AxSpan *scratch) {
    if (!o->has_radius) return s;
    local_shape(s,o,scratch);
    return scratch;
}

int ax_scene_part(AxScene scene, size_t index, AxOccurrence *part, AxSpan *local) {
    int status = ax_design_occurrence(scene,index,part,NULL);
    if (status != AX_OK) return status;
    local_shape(definition(scene,part->definition),part,local);
    return AX_OK;
}

static int check_occurrence(const AxSpan *s, const AxOccurrence *o) {
    if (!s || !o->id || !rigid(o->pose) || o->has_radius > 1) return AX_INVALID;
    if (!o->has_radius)
        return o->radius || o->origin.kind || o->origin.source ? AX_INVALID : AX_OK;
    if (!s->cylinder.mode || o->origin.kind > AX_ASSUMPTION) return AX_INVALID;
    AxSpan scratch;
    return ax_validate(effective(s,o,&scratch));
}

int ax_design_restore(AxDesign *d) {
    if (!d->info.id || !d->info.revision || d->info.state) return AX_INVALID;
    for (size_t i = 0; i < d->info.definitions; ++i) {
        const AxSpan *s = &d->definitions[i];
        /* The embedded record reader has already restored each span. */
        if (definition_index(d,s->id) != i) return AX_INVALID;
    }
    for (size_t i = 0; i < d->info.occurrences; ++i) {
        const AxOccurrence *o = &d->occurrences[i];
        if (occurrence_index(d,o->id) != i) return AX_INVALID;
        int status = check_occurrence(definition((AxScene){d,NULL},o->definition),o);
        if (status != AX_OK) return status;
    }
    return ax_new_state(&d->info.state,0);
}

int ax_locate(AxScene scene, uint64_t id, double u, double v, AxLocation *out) {
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    if (!out || !(u >= 0 && u <= 1 && v >= 0 && v <= 1)) return AX_INVALID;
    const AxOccurrence *o = occurrence(scene,id);
    if (!o) return AX_INVALID;
    const AxSpan *s = definition(scene,o->definition);
    if (s->cylinder.periodic && v == 1) v = 0;
    *out = (AxLocation){info.state,id,s->id,u,v};
    return AX_OK;
}

static int resolve(AxScene scene, AxLocation at, const AxOccurrence **o, const AxSpan **s) {
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    if (at.state != info.state) return AX_STALE;
    if (!(at.u >= 0 && at.u <= 1 && at.v >= 0 && at.v <= 1)) return AX_INVALID;
    *o = occurrence(scene,at.occurrence);
    if (!*o || (*o)->definition != at.definition) return AX_STALE;
    *s = definition(scene,at.definition);
    return AX_OK;
}

int ax_occurrence_at(AxScene scene, AxLocation at, AxOccurrence *out) {
    if (!out) return AX_INVALID;
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,at,&o,&s);
    if (status == AX_OK) *out = *o;
    return status;
}

int ax_world_point(AxScene scene, AxLocation at, AxPoint *out) {
    if (!out) return AX_INVALID;
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,at,&o,&s);
    if (status != AX_OK) return status;
    AxSpan scratch;
    AxPoint p;
    status = ax_point(effective(s,o,&scratch),at.u,at.v,&p);
    if (status != AX_OK) return status;
    p = ax_pose_point(o->pose,p);
    if (!ax_finite(p)) return AX_NUMERIC;
    *out = p;
    return AX_OK;
}

int ax_family_points(AxScene scene, AxLocation at, AxPlacedPoint *out,
                     size_t capacity, size_t *count) {
    if (!out || !count) return AX_INVALID;
    const AxOccurrence *selected;
    const AxSpan *s;
    int status = resolve(scene,at,&selected,&s);
    if (status != AX_OK) return status;
    AxDesignInfo info;
    status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    AxPoint shared;
    status = ax_point(s,at.u,at.v,&shared);
    if (status != AX_OK) return status;
    size_t n = 0;
    for (size_t i = 0; i < info.occurrences; ++i) {
        AxOccurrence o;
        status = ax_design_occurrence(scene,i,&o,NULL);
        if (status != AX_OK) return status;
        if (o.definition != selected->definition) continue;
        if (n == capacity) return AX_INVALID;
        AxPoint local = shared;
        if (o.has_radius && o.radius != s->forms[0].radius) {
            AxSpan scratch;
            status = ax_point(effective(s,&o,&scratch),at.u,at.v,&local);
            if (status != AX_OK) return status;
        }
        AxPoint p = ax_pose_point(o.pose,local);
        if (!ax_finite(p)) return AX_NUMERIC;
        at.occurrence = o.id;
        out[n++] = (AxPlacedPoint){at,p};
    }
    *count = n;
    return AX_OK;
}

static AxSection section(const AxSpan *s, double u) {
    return (AxSection){s->id,s->revision,u,s->state};
}

int ax_world_differential(AxScene scene, AxLocation at, AxDifferential *out) {
    if (!out) return AX_INVALID;
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,at,&o,&s);
    if (status != AX_OK) return status;
    AxSpan scratch;
    AxDifferential p;
    status = ax_differential(effective(s,o,&scratch),section(s,at.u),at.v,&p);
    if (status != AX_OK) return status;
    p.position = ax_pose_point(o->pose,p.position);
    p.du = rotate(o->pose,p.du);
    p.dv = rotate(o->pose,p.dv);
    if (!ax_finite(p.position) || !ax_finite(p.du) || !ax_finite(p.dv)) return AX_NUMERIC;
    *out = p;
    return AX_OK;
}

int ax_world_normal(AxScene scene, AxLocation at, AxPoint *out) {
    if (!out) return AX_INVALID;
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,at,&o,&s);
    if (status != AX_OK) return status;
    AxSpan scratch;
    AxPoint n;
    status = ax_normal(effective(s,o,&scratch),section(s,at.u),at.v,&n);
    if (status == AX_OK) *out = rotate(o->pose,n);
    return status;
}

static int propose(const AxDesign *d, enum Change change, const AxOccurrence *o,
                   const AxSpan *s, AxDesignEdit **out) {
    if (!out) return AX_INVALID;
    if (d->info.revision == UINT64_MAX) return AX_EXHAUSTED;
    AxDesignEdit *edit = calloc(1,sizeof *edit + (s ? sizeof *s : 0));
    if (!edit) return AX_MEMORY;
    edit->source = d->info.state;
    edit->change = change;
    int status = ax_new_state(&edit->state,1);
    if (o) edit->occurrence = *o;
    if (s) {
        edit->has_definition = 1;
        *edit->definition = *s;
        if (status == AX_OK && change == ADD)
            status = ax_new_state(&edit->definition->state,1);
    }
    if (status == AX_OK) *out = edit;
    else free(edit);
    return status;
}

int ax_design_add(const AxDesign *d, const AxSpan *s, AxOccurrence o, AxDesignEdit **out) {
    if (!d || !o.definition) return AX_INVALID;
    AxScene scene = {d,NULL};
    if (occurrence(scene,o.id)) return AX_CONFLICT;
    const AxSpan *existing = definition(scene,o.definition);
    if (s) {
        if (existing) return AX_CONFLICT;
        if (s->id != o.definition || !s->state || ax_is_preview(s)) return AX_INVALID;
        int status = ax_validate(s);
        if (status != AX_OK) return status;
    }
    int status = check_occurrence(s ? s : existing,&o);
    if (status != AX_OK) return status;
    return propose(d,ADD,&o,s,out);
}

static int change_occurrence(const AxDesign *d, const AxSpan *s, AxOccurrence next,
                             enum Change change, AxDesignEdit **out) {
    int status = check_occurrence(s,&next);
    if (status != AX_OK) return status;
    return propose(d,change,&next,NULL,out);
}

int ax_design_pose(const AxDesign *d, AxLocation at, AxPose pose, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    AxOccurrence next = *o;
    next.pose = pose;
    return change_occurrence(d,s,next,POSE,out);
}

int ax_design_move(const AxDesign *d, AxLocation at, AxPoint destination, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    AxPoint local;
    AxSpan scratch;
    status = ax_point(effective(s,o,&scratch),at.u,at.v,&local);
    if (status != AX_OK) return status;
    AxOccurrence next = *o;
    /* t + Y - (R x + t), eliminating translation before rounding. */
    next.pose.translation = ax_sub(destination,rotate(o->pose,local));
    return change_occurrence(d,s,next,POSE,out);
}

static int dimension(const AxDesign *d, AxLocation at, double value,
                     enum Change change, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode) return AX_INVALID;
    /* The selection identifies the owner even when it masks this input. */
    AxProposal p;
    AxSection observed = section(s,at.u);
    status = change == RADIUS ? ax_radius(s,observed,value,&p)
                              : ax_height(s,observed,value,&p);
    if (status != AX_OK) return status;
    /* Inheritors use the already validated definition. A local radius
       masks a shared radius entirely, but still inherits height. */
    if (change == HEIGHT) {
        for (size_t i = 0; i < d->info.occurrences; ++i) {
            const AxOccurrence *part = &d->occurrences[i];
            if (part->definition != s->id || !part->has_radius) continue;
            status = check_occurrence(&p.after,part);
            if (status != AX_OK) return status;
        }
    }
    return propose(d,change,NULL,&p.after,out);
}

int ax_shared_radius(const AxDesign *d, AxLocation at, double value, AxDesignEdit **out) {
    return dimension(d,at,value,RADIUS,out);
}

int ax_shared_height(const AxDesign *d, AxLocation at, double value, AxDesignEdit **out) {
    return dimension(d,at,value,HEIGHT,out);
}

static int exception(const AxDesign *d, AxLocation at, uint32_t present,
                     double value, AxOrigin origin, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode || (!present && !o->has_radius)) return AX_INVALID;
    AxOccurrence next = *o;
    next.has_radius = present;
    next.radius = value;
    next.origin = origin;
    return change_occurrence(d,s,next,LOCAL,out);
}

int ax_local_radius(const AxDesign *d, AxLocation at, double value,
                    AxOrigin origin, AxDesignEdit **out) {
    return exception(d,at,1,value,origin,out);
}

int ax_inherit_radius(const AxDesign *d, AxLocation at, AxDesignEdit **out) {
    return exception(d,at,0,0,(AxOrigin){0},out);
}

static int reserve_addition(AxDesign *d, int new_definition) {
    size_t n = d->info.occurrences;
    if (n >= SIZE_MAX / sizeof(AxOccurrence)) return AX_MEMORY;
    AxOccurrence *parts = realloc(d->occurrences,(n+1)*sizeof *parts);
    if (!parts) return AX_MEMORY;
    d->occurrences = parts;
    if (new_definition) {
        n = d->info.definitions;
        if (n >= SIZE_MAX / sizeof(AxSpan)) return AX_MEMORY;
        AxSpan *spans = realloc(d->definitions,(n+1)*sizeof *spans);
        if (!spans) return AX_MEMORY;
        d->definitions = spans;
    }
    return AX_OK;
}

int ax_design_accept(AxDesign *d, const AxDesignEdit *e) {
    if (!d || !e) return AX_INVALID;
    if (e->source != d->info.state) return AX_STALE;
    /* Proposals are opaque. The exact source and its validated change
       are still intact. Finish all fallible work before publishing either. */
    uint64_t state, span_state = 0;
    int status = ax_new_state(&state,0);
    if (status == AX_OK && e->has_definition) status = ax_new_state(&span_state,0);
    if (status == AX_OK && e->change == ADD) status = reserve_addition(d,e->has_definition);
    if (status != AX_OK) return status;
    if (e->has_definition) {
        size_t i = e->change == ADD ? d->info.definitions++ : definition_index(d,e->definition->id);
        d->definitions[i] = *e->definition;
        d->definitions[i].state = span_state;
    }
    if (e->occurrence.id) {
        size_t i = e->change == ADD ? d->info.occurrences++ : occurrence_index(d,e->occurrence.id);
        d->occurrences[i] = e->occurrence;
    }
    d->info.state = state;
    ++d->info.revision;
    return AX_OK;
}
