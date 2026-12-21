#include "design.h"
#include "projection.h"
#include "state.h"
#include "vector.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>

enum Change { ADD, POSE, RADIUS, HEIGHT, LOCAL, JOIN, REFERENCE };

/* Overlay one changed owner. Only ADD can introduce both kinds at once.
   No pointer into the accepted arrays survives in an edit. */
struct AxDesignEdit {
    uint64_t source, state;
    enum Change change;
    AxOccurrence occurrence;
    AxReference reference;
    AxPixel start, hit; /* transient evidence for a one-time fit */
    AxLocation fitted;
    size_t count;
    AxAttachment *joins;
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
    free(d->joins);
    free(d->definitions);
    free(d->occurrences);
    free(d);
}

void ax_edit_free(AxDesignEdit *edit) {
    if (edit) free(edit->joins);
    free(edit);
}

int ax_design_info(AxScene scene, AxDesignInfo *out) {
    if (!scene.design || !out) return AX_INVALID;
    AxDesignInfo info = scene.design->info;
    const AxDesignEdit *e = scene.edit;
    if (e) {
        if (e->source != info.state) return AX_STALE;
        info.state = e->state;
        if (e->change != REFERENCE) info.attachments = e->count;
        ++info.revision;
        if (e->change == ADD) {
            ++info.occurrences;
            if (e->has_definition) ++info.definitions;
        }
    }
    *out = info;
    return AX_OK;
}

int ax_scene_reference(AxScene scene, AxReference *out) {
    if (!out) return AX_INVALID;
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    *out = scene.edit && scene.edit->change == REFERENCE ?
           scene.edit->reference : scene.design->reference;
    return AX_OK;
}

int ax_design_project(AxScene scene, AxLocation at, AxPixel *out) {
    AxReference ref;
    AxPoint point;
    int status = ax_scene_reference(scene,&ref);
    if (status == AX_OK) status = ax_world_point(scene,at,&point);
    return status == AX_OK ? ax_project(&ref,point,out) : status;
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

static const AxAttachment *joint(AxScene scene, uint64_t child) {
    if (scene.edit && scene.edit->change == REFERENCE) scene.edit = NULL;
    size_t n = scene.edit ? scene.edit->count : scene.design->info.attachments;
    const AxAttachment *links = scene.edit ? scene.edit->joins : scene.design->joins;
    for (size_t i = 0; i < n; ++i)
        if (links[i].child == child) return &links[i];
    return NULL;
}

int ax_design_attachment(AxScene scene, uint64_t child, AxAttachment *out) {
    AxDesignInfo info;
    int status = ax_design_info(scene,&info);
    if (status != AX_OK) return status;
    if (!out || !occurrence(scene,child)) return AX_INVALID;
    const AxAttachment *link = joint(scene,child);
    *out = link ? *link : (AxAttachment){.child=child};
    return AX_OK;
}

/* Subtract in the child frame first. At the join this returns the
   parent's actual point without subtracting and adding a world offset. */
static AxPoint placed(const AxOccurrence *o, const AxAttachment *link, AxPoint p) {
    if (!link) return ax_pose_point(o->pose,p);
    return ax_add(link->world,rotate(o->pose,ax_sub(p,link->anchor)));
}

static AxPose placement(AxScene scene, const AxOccurrence *o) {
    AxPose pose = o->pose;
    const AxAttachment *link = joint(scene,o->id);
    if (link) pose.translation = placed(o,link,(AxPoint){0});
    return pose;
}

static int shape_changed(AxScene scene, const AxOccurrence *o) {
    const AxDesignEdit *e = scene.edit;
    if (e->change == LOCAL && e->occurrence.id == o->id) {
        AxScene before = {scene.design,NULL};
        const AxSpan *s = definition(before,o->definition);
        return radius(s,occurrence(before,o->id)) != radius(s,o);
    }
    if (!e->has_definition || e->definition->id != o->definition) return 0;
    const AxSpan *s = definition((AxScene){scene.design,NULL},o->definition);
    return s && (radius(s,o) != radius(e->definition,o) ||
                 s->cylinder.height != e->definition->cylinder.height);
}

static uint32_t effects(AxScene scene, const AxOccurrence *old, const AxOccurrence *next) {
    const AxDesignEdit *e = scene.edit;
    AxScene before = {scene.design,NULL};
    uint32_t bits = same_pose(placement(before,old),next->pose) ? 0 : AX_PLACEMENT_CHANGED;
    if (shape_changed(scene,next)) bits |= AX_SHAPE_CHANGED;
    if (e->change == JOIN && e->occurrence.id == old->id) bits |= AX_ATTACHMENT_CHANGED;
    if (old->has_radius != next->has_radius) bits |= AX_OWNER_CHANGED;
    if (old->origin.kind != next->origin.kind || old->origin.source != next->origin.source)
        bits |= AX_ORIGIN_CHANGED;
    if (e->change == RADIUS && old->definition == e->definition->id && old->has_radius)
        bits |= AX_RADIUS_MASKED;
    return bits;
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
        out->pose = placement(scene,out);
        if (impact) *impact = e ? effects(scene,old,out) : 0;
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

static int local_point(AxScene scene, const AxOccurrence *o, double u, double v, AxPoint *out) {
    AxSpan scratch;
    return ax_point(effective(definition(scene,o->definition),o,&scratch),u,v,out);
}

/* Find a parent whose own placement is already known. Existing chains
   retain their order on ordinary shape edits. No iterative constraint solve. */
static int resolve_joins(AxScene scene, AxAttachment *links, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        size_t k = i;
        const AxAttachment *up = NULL;
        for (; k < count; ++k) {
            up = joint(scene,links[k].parent);
            if (!up || up < links+i) break;
        }
        if (k == count) return AX_CYCLE;
        AxAttachment swap = links[k];
        links[k] = links[i];
        links[i] = swap;
        AxAttachment *link = links+i;
        const AxOccurrence *child = occurrence(scene,link->child);
        const AxOccurrence *parent = occurrence(scene,link->parent);
        if (!child || !parent || joint(scene,child->id) != link) return AX_INVALID;
        /* Existing links carry their last resolved points into a preview.
           Only evaluate an endpoint again when its inputs changed. */
        const AxDesignEdit *edit = scene.edit;
        int fresh = !edit || (edit->change == JOIN && edit->occurrence.id == child->id);
        if (fresh || shape_changed(scene,child)) {
            int status = local_point(scene,child,link->u,link->v,&link->anchor);
            if (status != AX_OK) return status;
        }
        int moved = fresh || edit->occurrence.id == parent->id;
        if (!moved && up) {
            const AxAttachment *previous = joint((AxScene){scene.design,NULL},parent->id);
            moved = !previous || !same_vector(previous->world,up->world) ||
                    !same_vector(previous->anchor,up->anchor);
        }
        if (moved || shape_changed(scene,parent)) {
            AxPoint p;
            int status = local_point(scene,parent,link->parent_u,link->parent_v,&p);
            if (status != AX_OK) return status;
            link->world = placed(parent,up,p);
        }
        if (!ax_finite(link->world) || !ax_finite(placed(child,link,(AxPoint){0})))
            return AX_NUMERIC;
    }
    return AX_OK;
}

int ax_design_restore(AxDesign *d) {
    if (!d->info.id || !d->info.revision || d->info.state) return AX_INVALID;
    if (d->reference.image) {
        int status = ax_check_reference(&d->reference);
        if (status != AX_OK) return status;
    }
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
    int status = resolve_joins((AxScene){d,NULL},d->joins,d->info.attachments);
    return status == AX_OK ? ax_new_state(&d->info.state,0) : status;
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
    if (status == AX_OK) {
        *out = *o;
        out->pose = placement(scene,o);
    }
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
    p = placed(o,joint(scene,o->id),p);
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
        AxPoint p = placed(&o,joint(scene,o.id),local);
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
    p.position = placed(o,joint(scene,o->id),p.position);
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

static void inputs(const AxSpan *s, AxLocation owner, AxGuideFit *pair) {
    pair[0] = (AxGuideFit){.owner=owner,.dimension=AX_SHARED_RADIUS,.current=s->forms[0].radius};
    pair[1] = (AxGuideFit){.owner=owner,.dimension=AX_SHARED_HEIGHT,.current=s->cylinder.height};
}

/* Walk from the selected point to the free root once. Each definition
   contributes two columns, even when it occurs on both sides of a join.
   With a specified owner the caller seeds exactly one pair. */
static int trace_inputs(AxScene scene, AxLocation at, uint64_t only,
                        AxGuideFit *rows, size_t *used) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,at,&o,&s);
    if (status != AX_OK) return status;
    for (;;) {
        const AxAttachment *link = joint(scene,o->id);
        if (s->cylinder.mode && (!only || only == s->id) &&
            !(link && at.u == link->u && at.v == link->v)) {
            size_t i = 0;
            while (i < *used && rows[i].owner.definition != s->id) i += 2;
            if (i == *used) {
                inputs(s,at,rows+i);
                *used += 2;
            }
            AxCylinderResponse p, anchor = {0};
            status = ax_cylinder_response(s,section(s,at.u),at.v,&p);
            if (status == AX_OK && link)
                status = ax_cylinder_response(s,section(s,link->u),link->v,&anchor);
            if (status != AX_OK) return status;
            /* An exception masks radius only. Height and parent motion
               still apply. The effective radius drops out of both fields. */
            if (!o->has_radius) {
                AxPoint radial = rotate(o->pose,ax_sub(p.radius,anchor.radius));
                rows[i].per_mm = ax_add(rows[i].per_mm,radial);
                if (!only) rows[i].owner = at;
            }
            AxPoint axial = rotate(o->pose,ax_sub(p.height,anchor.height));
            rows[i+1].per_mm = ax_add(rows[i+1].per_mm,axial);
        }
        if (!link) break;
        o = occurrence(scene,link->parent);
        s = definition(scene,o->definition);
        at = (AxLocation){at.state,o->id,s->id,link->parent_u,link->parent_v};
    }
    for (size_t i = 0; i < *used; ++i)
        if (!ax_finite(rows[i].per_mm)) return AX_NUMERIC;
    return AX_OK;
}

static int owner_inputs(AxScene scene, AxLocation at, AxLocation owner, AxGuideFit pair[2]) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve(scene,owner,&o,&s);
    if (status != AX_OK) return status;
    if (!s->cylinder.mode) return AX_INVALID;
    inputs(s,owner,pair);
    size_t used = 2;
    return trace_inputs(scene,at,owner.definition,pair,&used);
}

int ax_world_cylinder_response(AxScene scene, AxLocation at, AxLocation owner,
                               AxCylinderResponse *out) {
    if (!out) return AX_INVALID;
    AxGuideFit pair[2];
    int status = owner_inputs(scene,at,owner,pair);
    if (status == AX_OK) *out = (AxCylinderResponse){pair[0].per_mm,pair[1].per_mm};
    return status;
}

int ax_world_radius_response(AxScene scene, AxLocation at, AxLocation owner,
                             AxRadiusResponse *out) {
    if (!out) return AX_INVALID;
    AxGuideFit pair[2];
    int status = owner_inputs(scene,at,owner,pair);
    if (status == AX_OK) *out = (AxRadiusResponse){pair[0].per_mm,pair[0].current};
    return status;
}

static int preview_joins(const AxDesign *d, AxDesignEdit *edit, const AxAttachment *add) {
    size_t count = d->info.attachments;
    if (edit->change == JOIN) {
        if (add) ++count;
        else --count;
    }
    if (!count) return AX_OK;
    edit->joins = calloc(count,sizeof *edit->joins);
    if (!edit->joins) return AX_MEMORY;
    for (size_t i = 0; i < d->info.attachments; ++i) {
        if (edit->change == JOIN && !add && d->joins[i].child == edit->occurrence.id) continue;
        edit->joins[edit->count++] = d->joins[i];
    }
    if (add) edit->joins[edit->count++] = *add;
    if (edit->change == ADD) return AX_OK;
    return resolve_joins((AxScene){d,edit},edit->joins,count);
}

static int propose(const AxDesign *d, enum Change change, const AxOccurrence *o,
                   const AxSpan *s, const AxAttachment *add, AxDesignEdit **out) {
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
    if (status == AX_OK && change != REFERENCE) status = preview_joins(d,edit,add);
    if (status == AX_OK) *out = edit;
    else ax_edit_free(edit);
    return status;
}

int ax_design_reference(const AxDesign *d, AxReference reference, AxDesignEdit **out) {
    if (!d || !out) return AX_INVALID;
    int status = ax_check_reference(&reference);
    if (status != AX_OK) return status;
    if (d->reference.image == reference.image &&
        (d->reference.width != reference.width || d->reference.height != reference.height))
        return AX_INVALID;
    status = propose(d,REFERENCE,NULL,NULL,NULL,out);
    if (status == AX_OK) (*out)->reference = reference;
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
    return propose(d,ADD,&o,s,NULL,out);
}

static int change_occurrence(const AxDesign *d, const AxSpan *s, AxOccurrence next,
                             enum Change change, AxDesignEdit **out) {
    int status = check_occurrence(s,&next);
    if (status != AX_OK) return status;
    return propose(d,change,&next,NULL,NULL,out);
}

int ax_design_attach(const AxDesign *d, AxLocation child, AxLocation parent,
                     AxDesignEdit **out) {
    AxScene scene = {d,NULL};
    const AxOccurrence *o, *p;
    const AxSpan *s, *base;
    int status = resolve(scene,child,&o,&s);
    if (status == AX_OK) status = resolve(scene,parent,&p,&base);
    if (status != AX_OK) return status;
    if (joint(scene,o->id)) return AX_ATTACHED;
    AxAttachment link = {.child=o->id,.parent=p->id,.u=child.u,.v=child.v,
                         .parent_u=parent.u,.parent_v=parent.v};
    if (s->cylinder.periodic && link.v == 1) link.v = 0;
    if (base->cylinder.periodic && link.parent_v == 1) link.parent_v = 0;
    AxOccurrence next = *o;
    next.pose.translation = (AxPoint){0};
    return propose(d,JOIN,&next,NULL,&link,out);
}

int ax_design_detach(const AxDesign *d, AxLocation child, AxDesignEdit **out) {
    AxScene scene = {d,NULL};
    AxOccurrence next;
    int status = ax_occurrence_at(scene,child,&next);
    if (status != AX_OK) return status;
    if (!joint(scene,next.id)) return AX_INVALID;
    /* The resolved translation becomes the new free placement. */
    return propose(d,JOIN,&next,NULL,NULL,out);
}

int ax_design_orient(const AxDesign *d, AxLocation at, AxPoint x, AxPoint y,
                     AxPoint z, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    AxOccurrence next = *o;
    next.pose = (AxPose){x,y,z,o->pose.translation};
    return change_occurrence(d,s,next,POSE,out);
}

int ax_design_pose(const AxDesign *d, AxLocation at, AxPose pose, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    if (joint((AxScene){d,NULL},o->id)) return AX_ATTACHED;
    AxOccurrence next = *o;
    next.pose = pose;
    return change_occurrence(d,s,next,POSE,out);
}

int ax_design_move(const AxDesign *d, AxLocation at, AxPoint destination, AxDesignEdit **out) {
    const AxOccurrence *o;
    const AxSpan *s;
    int status = resolve((AxScene){d,NULL},at,&o,&s);
    if (status != AX_OK) return status;
    if (joint((AxScene){d,NULL},o->id)) return AX_ATTACHED;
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
    return propose(d,change,NULL,&p.after,NULL,out);
}

int ax_shared_radius(const AxDesign *d, AxLocation at, double value, AxDesignEdit **out) {
    return dimension(d,at,value,RADIUS,out);
}

static int point_guide(const AxDesign *d, AxLocation point, AxGuideStep *guide) {
    AxPoint world;
    int status = ax_world_point((AxScene){d,NULL},point,&world);
    if (status != AX_OK) return status;
    return ax_guide_plane(&d->reference,world,guide);
}

/* Re-evaluate the exact edit through the ordinary proposal path. This
   includes protections, masked inputs and all consequential placements. */
static int fit_input(const AxDesign *d, AxLocation point, AxGuideStep *guide,
                     AxGuideFit *fit, int omit_unchanged) {
    int height = fit->dimension == AX_SHARED_HEIGHT;
    int status = ax_dimension_on_guide(guide,fit->per_mm,fit->current,height,&fit->proposed);
    if (status != AX_OK) return status;
    if (omit_unchanged && fit->proposed == fit->current) return AX_NO_EFFECT;
    AxDesignEdit *edit;
    status = dimension(d,fit->owner,fit->proposed,height ? HEIGHT : RADIUS,&edit);
    if (status != AX_OK) return status;
    AxScene preview = {d,edit};
    AxLocation candidate;
    AxPoint world;
    status = ax_locate(preview,point.occurrence,point.u,point.v,&candidate);
    if (status == AX_OK) status = ax_world_point(preview,candidate,&world);
    if (status == AX_OK) status = ax_check_segment(&d->reference,world,guide);
    if (status != AX_OK) {
        ax_edit_free(edit);
        return status;
    }
    edit->start = guide->start;
    edit->hit = guide->hit;
    edit->fitted = point;
    fit->edit = edit;
    return AX_OK;
}

static int fit_owner(const AxDesign *d, AxLocation point, AxLocation owner,
                     uint32_t input, AxDesignEdit **out) {
    if (!d || !out) return AX_INVALID;
    AxGuideFit pair[2];
    AxGuideStep guide;
    int status = owner_inputs((AxScene){d,NULL},point,owner,pair);
    if (status == AX_OK) status = point_guide(d,point,&guide);
    if (status == AX_OK) status = fit_input(d,point,&guide,&pair[input],0);
    if (status == AX_OK) *out = pair[input].edit;
    return status;
}

int ax_design_fit_radius(const AxDesign *d, AxLocation point, AxLocation owner,
                         AxDesignEdit **out) {
    return fit_owner(d,point,owner,AX_SHARED_RADIUS,out);
}

int ax_design_fit_height(const AxDesign *d, AxLocation point, AxLocation owner,
                         AxDesignEdit **out) {
    return fit_owner(d,point,owner,AX_SHARED_HEIGHT,out);
}

void ax_free_fits(AxGuideFit *fits, size_t count) {
    for (size_t i = 0; i < count; ++i) ax_edit_free(fits[i].edit);
    free(fits);
}

int ax_design_fits(const AxDesign *d, AxLocation point, AxGuideFit **out, size_t *count) {
    if (!d || !out || !count) return AX_INVALID;
    AxGuideStep guide;
    int status = point_guide(d,point,&guide);
    if (status != AX_OK) return status;
    size_t limit = d->info.attachments + 1;
    if (limit > d->info.definitions) limit = d->info.definitions;
    AxGuideFit *rows = calloc(limit,2*sizeof *rows);
    if (!rows) return AX_MEMORY;
    size_t used = 0, offered = 0;
    status = trace_inputs((AxScene){d,NULL},point,0,rows,&used);
    if (status != AX_OK) {
        free(rows);
        return status;
    }
    for (size_t i = 0; i < used; ++i) {
        if (same_vector(rows[i].per_mm,(AxPoint){0})) continue;
        status = fit_input(d,point,&guide,rows+i,1);
        if (status == AX_MEMORY || status == AX_EXHAUSTED) {
            ax_free_fits(rows,offered);
            return status;
        }
        if (status == AX_OK) rows[offered++] = rows[i];
    }
    if (!offered) {
        free(rows);
        rows = NULL;
    }
    *out = rows;
    *count = offered;
    return AX_OK;
}

int ax_fit_pixels(const AxDesignEdit *edit, AxPixel *before, AxPixel *after) {
    if (!edit || !edit->hit.depth || !before || !after) return 0;
    *before = edit->start;
    *after = edit->hit;
    return 1;
}

/* A mark keeps predictions in original fit order, including choices ruled
   out elsewhere. Reconsidering a mark never requires solving the guide. */
typedef struct FitMark {
    struct FitMark *next;
    AxLocation point;
    double x, y, tolerance;
    AxPixel pixels[];
} FitMark;

struct AxFitEvidence {
    const AxDesign *design;
    const AxGuideFit *fits;
    size_t count, remaining;
    FitMark *marks, *prediction;
    size_t misses[]; /* number of current marks each fit disagrees with */
};

static int check_fits(const AxDesign *d, const AxGuideFit *fits, size_t count) {
    if (!d || !fits || !count) return AX_INVALID;
    for (size_t i = 0; i < count; ++i) {
        const AxDesignEdit *edit = fits[i].edit;
        if (!edit || !edit->fitted.state) return AX_INVALID;
        if (edit->source != d->info.state) return AX_STALE;
    }
    return AX_OK;
}

int ax_fit_evidence_create(const AxDesign *d, const AxGuideFit *fits, size_t count,
                           AxFitEvidence **out) {
    if (!out) return AX_INVALID;
    int rc = check_fits(d,fits,count);
    if (rc != AX_OK) return rc;
    AxFitEvidence *e = calloc(1,sizeof *e + count*sizeof *e->misses);
    if (!e) return AX_MEMORY;
    e->design = d;
    e->fits = fits;
    e->count = e->remaining = count;
    *out = e;
    return AX_OK;
}

void ax_fit_evidence_free(AxFitEvidence *e) {
    if (!e) return;
    while (e->marks) {
        FitMark *m = e->marks;
        e->marks = m->next;
        free(m);
    }
    free(e->prediction);
    free(e);
}

static int same_address(AxLocation a, AxLocation b) {
    return a.state == b.state && a.occurrence == b.occurrence &&
           a.definition == b.definition && a.u == b.u && a.v == b.v;
}

static FitMark **mark_slot(AxFitEvidence *e, AxLocation point) {
    FitMark **slot = &e->marks;
    while (*slot && !same_address((*slot)->point,point)) slot = &(*slot)->next;
    return slot;
}

static int in_frame(const AxReference *ref, AxPixel p) {
    return p.depth > 0 && p.x >= 0 && p.x <= ref->width && p.y >= 0 && p.y <= ref->height;
}

static double mark_gap(const FitMark *m, size_t i) {
    AxPixel p = m->pixels[i];
    return p.depth ? hypot(p.x-m->x,p.y-m->y) : INFINITY;
}

size_t ax_compatible_count(const AxFitEvidence *e) {
    return e && e->fits[0].edit->source == e->design->info.state ? e->remaining : 0;
}

int ax_fit_compatible(const AxFitEvidence *e, size_t i) {
    return ax_compatible_count(e) && i < e->count && !e->misses[i];
}

static FitMark *new_mark(size_t count) {
    return calloc(1,sizeof(FitMark) + count*sizeof(AxPixel));
}

/* Reuse the search result. Only fill missing predictions when an actual
   observation arrives, so a later revision can reopen any original fit. */
static int predict_mark(AxFitEvidence *e, AxLocation at, FitMark **out) {
    const AxDesign *d = e->design;
    const AxOccurrence *o;
    const AxSpan *s;
    int rc = resolve((AxScene){d,NULL},at,&o,&s);
    if (rc != AX_OK) return rc;
    FitMark *m = e->prediction;
    if (m && same_address(m->point,at)) e->prediction = NULL;
    else m = new_mark(e->count);
    if (!m) return AX_MEMORY;
    m->point = at;
    for (size_t i = 0; i < e->count; ++i) {
        if (m->pixels[i].depth) continue;
        AxScene scene = {d,e->fits[i].edit};
        AxLocation p = at;
        p.state = scene.edit->state;
        AxPixel pixel;
        rc = ax_design_project(scene,p,&pixel);
        if (rc == AX_BEHIND) continue;
        if (rc != AX_OK) {
            free(m);
            return rc;
        }
        if (in_frame(&d->reference,pixel)) m->pixels[i] = pixel;
    }
    *out = m;
    return AX_OK;
}

/* Only crossing zero changes membership in the next search. */
static void update_miss(AxFitEvidence *e, size_t i, int before, int after) {
    if (before == after) return;
    if (after) {
        if (e->misses[i]++ == 0) --e->remaining;
    } else if (--e->misses[i] == 0) ++e->remaining;
}

static int set_mark(AxFitEvidence *e, FitMark **slot, AxLocation at,
                    double x, double y, double tolerance, double *gaps) {
    FitMark *old = *slot, *m = old;
    if (!old || !same_address(old->point,at)) {
        int rc = predict_mark(e,at,&m);
        if (rc != AX_OK) return rc;
    }
    for (size_t i = 0; i < e->count; ++i) {
        AxPixel p = m->pixels[i];
        double gap = p.depth ? hypot(p.x-x,p.y-y) : INFINITY;
        if (gaps) gaps[i] = gap;
        update_miss(e,i,old && mark_gap(old,i) > old->tolerance,gap > tolerance);
    }
    m->x = x;
    m->y = y;
    m->tolerance = tolerance;
    if (old != m) {
        m->next = old ? old->next : NULL;
        *slot = m;
        free(old);
    }
    return AX_OK;
}

int ax_match_fits(AxFitEvidence *e, AxLocation at, double x, double y,
                  double tolerance, double *gaps) {
    if (!e || !isfinite(tolerance) || tolerance < 0) return AX_INVALID;
    const AxReference *ref = &e->design->reference;
    if (!(x >= 0 && x <= ref->width && y >= 0 && y <= ref->height)) return AX_INVALID;
    if (e->fits[0].edit->source != e->design->info.state) return AX_STALE;
    return set_mark(e,mark_slot(e,at),at,x,y,tolerance,gaps);
}

int ax_fit_tolerance(AxFitEvidence *e, AxLocation at, double tolerance) {
    if (!e || !isfinite(tolerance) || tolerance < 0) return AX_INVALID;
    if (e->fits[0].edit->source != e->design->info.state) return AX_STALE;
    FitMark *m = *mark_slot(e,at);
    if (!m) return AX_INCOMPLETE;
    for (size_t i = 0; i < e->count; ++i) {
        double gap = mark_gap(m,i);
        update_miss(e,i,gap > m->tolerance,gap > tolerance);
    }
    m->tolerance = tolerance;
    return AX_OK;
}

int ax_rebind_fit_mark(AxFitEvidence *e, AxLocation from, AxLocation to, double *gaps) {
    if (!e) return AX_INVALID;
    if (e->fits[0].edit->source != e->design->info.state) return AX_STALE;
    FitMark **slot = mark_slot(e,from);
    FitMark *m = *slot;
    if (!m) return AX_INCOMPLETE;
    if (*mark_slot(e,to)) return AX_OCCUPIED;
    return set_mark(e,slot,to,m->x,m->y,m->tolerance,gaps);
}

int ax_remove_fit_mark(AxFitEvidence *e, AxLocation point) {
    if (!e) return AX_INVALID;
    if (e->fits[0].edit->source != e->design->info.state) return AX_STALE;
    FitMark **slot = mark_slot(e,point);
    FitMark *m = *slot;
    if (!m) return AX_INCOMPLETE;
    for (size_t i = 0; i < e->count; ++i)
        update_miss(e,i,mark_gap(m,i) > m->tolerance,0);
    *slot = m->next;
    free(m);
    return AX_OK;
}

/* A fit changes one definition and possibly several placements. Resolve
   those dependencies once per occurrence, outside the material samples. */
typedef struct {
    const AxAttachment *link;
    const AxSpan *changed;
    size_t fit;
    double station;
    AxProfile profile;
    AxPixel pixel;
} FitView;

static int compare_point(const AxReference *ref, const AxOccurrence *o, const AxSpan *base,
                         AxLocation at, size_t index, FitView *views, size_t count,
                         AxFitComparison *best, AxPixel *pixels) {
    AxPoint shared = {0};
    int have_shared = 0;
    for (size_t i = 0; i < count; ++i) {
        FitView *view = views+i;
        AxPoint local;
        if (!view->changed && have_shared) local = shared;
        else {
            if (view->station != at.u) {
                AxSpan scratch;
                const AxSpan *s = effective(view->changed ? view->changed : base,o,&scratch);
                int rc = ax_profile(s,section(s,at.u),&view->profile);
                if (rc != AX_OK) return rc;
                view->station = at.u;
            }
            int rc = ax_evaluate(&view->profile,at.v,&local);
            if (rc != AX_OK) return rc;
            if (!view->changed) {
                shared = local;
                have_shared = 1;
            }
        }
        AxPoint world = placed(o,view->link,local);
        int rc = ax_project(ref,world,&view->pixel);
        if (rc == AX_BEHIND) return AX_OK;
        if (rc != AX_OK) return rc;
        if (!in_frame(ref,view->pixel)) return AX_OK;
    }

    AxFitComparison here = {.point=at,.candidate=index,.min_px=DBL_MAX};
    for (size_t i = 1; i < count; ++i) {
        AxPixel a = views[i].pixel;
        for (size_t j = 0; j < i; ++j) {
            AxPixel b = views[j].pixel;
            double gap = hypot(a.x-b.x,a.y-b.y);
            if (gap < best->min_px) return AX_OK;
            if (gap < here.min_px) {
                here.min_px = gap;
                here.closest[0] = views[j].fit;
                here.closest[1] = views[i].fit;
            }
            if (gap > here.max_px) here.max_px = gap;
        }
    }
    if (best->point.state && here.min_px == best->min_px && here.max_px <= best->max_px)
        return AX_OK;
    *best = here;
    for (size_t i = 0; i < count; ++i) pixels[views[i].fit] = views[i].pixel;
    return AX_OK;
}

static int distinguish(const AxDesign *d, const AxGuideFit *fits, size_t total,
                       AxFitEvidence *e, const AxLocation *points, size_t npoints,
                       AxFitComparison *out, AxPixel *pixels) {
    size_t count = e ? e->remaining : total;
    FitView *views = calloc(count,sizeof *views);
    if (!views) return AX_MEMORY;
    for (size_t i = 0, j = 0; i < total; ++i)
        if (!e || !e->misses[i]) views[j++].fit = i;
    AxScene accepted = {d,NULL};
    AxFitComparison best = {0};
    int rc = AX_OK;
    size_t limit = npoints ? npoints : d->info.occurrences;
    for (size_t k = 0; k < limit && rc == AX_OK; ++k) {
        const AxOccurrence *o;
        const AxSpan *s;
        if (npoints) {
            rc = resolve(accepted,points[k],&o,&s);
            if (rc != AX_OK) break;
        } else {
            o = d->occurrences+k;
            s = definition(accepted,o->definition);
        }
        const AxAttachment *link = joint(accepted,o->id);
        int affected = 0;
        for (size_t i = 0; i < count; ++i) {
            AxScene scene = {d,fits[views[i].fit].edit};
            views[i].station = -1;
            views[i].link = joint(scene,o->id);
            views[i].changed = shape_changed(scene,o) ? scene.edit->definition : NULL;
            if (views[i].changed || (link && !same_vector(link->world,views[i].link->world)))
                affected = 1;
        }
        if (npoints) {
            rc = compare_point(&d->reference,o,s,points[k],k,views,count,&best,pixels);
            continue;
        }
        if (!affected) continue;

        /* Prefer retained addresses on ties. The remaining probes cover
           both rims, the middle and any independently decided section. */
        struct Address { double u,v; } probes[1+AX_POINTS+4*5];
        size_t n = 0;
        if (link) probes[n++] = (struct Address){link->u,link->v};
        for (int i = 0; i < AX_POINTS && s->points[i].mode; ++i)
            probes[n++] = (struct Address){s->points[i].u.station,s->points[i].v};
        double stations[] = {0,1,0.5,s->region.station};
        for (int i = 0; i < (s->mode ? 4 : 3); ++i)
            for (int j = 0; j < (s->cylinder.periodic ? 4 : 5); ++j)
                probes[n++] = (struct Address){stations[i],j*0.25};
        AxLocation seed = fits[0].edit->fitted;
        for (size_t i = 0; i < n && rc == AX_OK; ++i) {
            AxLocation at = {d->info.state,o->id,s->id,probes[i].u,probes[i].v};
            if (same_address(at,seed) || (e && *mark_slot(e,at))) continue;
            rc = compare_point(&d->reference,o,s,at,SIZE_MAX,views,count,&best,pixels);
        }
    }
    free(views);
    if (rc == AX_OK) *out = best;
    return rc;
}

int ax_distinguish_fits(const AxDesign *d, const AxGuideFit *fits, size_t count,
                        const AxLocation *points, size_t npoints,
                        AxFitComparison *out, AxPixel *pixels) {
    if (count < 2 || (npoints && !points) || !out || !pixels) return AX_INVALID;
    int rc = check_fits(d,fits,count);
    if (rc != AX_OK) return rc;
    return distinguish(d,fits,count,NULL,points,npoints,out,pixels);
}

int ax_distinguish_remaining(AxFitEvidence *e, const AxLocation *points, size_t npoints,
                             AxFitComparison *out, const AxPixel **pixels) {
    if (!e || (npoints && !points) || !out || !pixels) return AX_INVALID;
    if (e->fits[0].edit->source != e->design->info.state) return AX_STALE;
    if (e->remaining < 2) {
        *out = (AxFitComparison){0};
        *pixels = NULL;
        return AX_OK;
    }
    FitMark *m = new_mark(e->count);
    if (!m) return AX_MEMORY;
    int rc = distinguish(e->design,e->fits,e->count,e,points,npoints,out,m->pixels);
    if (rc != AX_OK) {
        free(m);
        return rc;
    }
    free(e->prediction);
    m->point = out->point;
    e->prediction = m;
    *pixels = m->point.state ? m->pixels : NULL;
    return AX_OK;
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
    if (e->change == REFERENCE) {
        d->reference = e->reference;
        d->info.state = state;
        ++d->info.revision;
        return AX_OK;
    }
    if (e->count > d->info.attachments) {
        AxAttachment *links = realloc(d->joins,e->count*sizeof *links);
        if (!links) return AX_MEMORY;
        d->joins = links;
    }
    if (e->count) memcpy(d->joins,e->joins,e->count*sizeof *d->joins);
    d->info.attachments = e->count;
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
