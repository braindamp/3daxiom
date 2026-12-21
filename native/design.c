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

int ax_world_radius_response(AxScene scene, AxLocation at, AxLocation owner,
                             AxRadiusResponse *out) {
    if (!out) return AX_INVALID;
    const AxOccurrence *o;
    const AxSpan *s, *source;
    int status = resolve(scene,owner,&o,&source);
    if (status != AX_OK) return status;
    if (!source->cylinder.mode) return AX_INVALID;
    status = resolve(scene,at,&o,&s);
    if (status != AX_OK) return status;

    /* Expand the point relation up to the free root. A local exception
       cancels only this part's term. Its parent can still carry motion. */
    AxPoint sum = {0};
    double u = at.u, v = at.v;
    for (;;) {
        const AxAttachment *link = joint(scene,o->id);
        if (o->definition == source->id && !o->has_radius &&
            !(link && u == link->u && v == link->v)) {
            AxRadiusResponse p, anchor = {0};
            AxSection ref = section(source,u);
            status = ax_radius_response(source,ref,v,ref,&p);
            if (status == AX_OK && link)
                status = ax_radius_response(source,section(source,link->u),link->v,ref,&anchor);
            if (status != AX_OK) return status;
            sum = ax_add(sum,rotate(o->pose,ax_sub(p.per_mm,anchor.per_mm)));
        }
        if (!link) break;
        o = occurrence(scene,link->parent);
        u = link->parent_u;
        v = link->parent_v;
    }
    if (!ax_finite(sum)) return AX_NUMERIC;
    *out = (AxRadiusResponse){sum,source->forms[0].radius};
    return AX_OK;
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

int ax_design_fit_radius(const AxDesign *d, AxLocation point, AxLocation owner,
                         AxDesignEdit **out) {
    if (!d || !out) return AX_INVALID;
    AxScene accepted = {d,NULL};
    AxRadiusResponse response;
    int status = ax_world_radius_response(accepted,point,owner,&response);
    if (status != AX_OK) return status;
    AxPoint world;
    status = ax_world_point(accepted,point,&world);
    if (status != AX_OK) return status;
    AxGuideStep step;
    double radius;
    status = ax_radius_on_guide(&d->reference,world,response,&step,&radius);
    if (status != AX_OK) return status;

    /* Only the shared dimension changes. Revisit the same material point
       after the ordinary edit has resolved all dependent placements. */
    AxDesignEdit *edit;
    status = ax_shared_radius(d,owner,radius,&edit);
    if (status != AX_OK) return status;
    AxScene preview = {d,edit};
    AxLocation candidate;
    status = ax_locate(preview,point.occurrence,point.u,point.v,&candidate);
    if (status == AX_OK) status = ax_world_point(preview,candidate,&world);
    if (status == AX_OK) status = ax_check_segment(&d->reference,world,&step);
    if (status != AX_OK) {
        ax_edit_free(edit);
        return status;
    }
    edit->start = step.start;
    edit->hit = step.hit;
    *out = edit;
    return AX_OK;
}

int ax_fit_pixels(const AxDesignEdit *edit, AxPixel *before, AxPixel *after) {
    if (!edit || !edit->hit.depth || !before || !after) return 0;
    *before = edit->start;
    *after = edit->hit;
    return 1;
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
