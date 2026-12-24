#pragma once
#include "Runner.h"
#include <algorithm>

namespace gm {
// Query position and mask are invariant while native collision tests run.
// Reject distant, unrotated candidates before computing rounded pixel boxes.
// The exact test still handles rotation, masks and subpixel boundaries.
struct PlaceQuery {
    Runner& rt;
    Instance* self;
    double x,y;
    Runner::BBox bounds;
    PlaceQuery(Runner& r,Instance* s,double px,double py)
        : rt(r),self(s),x(px),y(py),bounds(r.bboxAt(s,px,py)) {}
    bool operator()(Instance* i) const {
        if(i==self) return false;
        if(i->imageAngle==0) {
            auto index=rt.maskSprite(i);
            if(index<0) return false;
            const auto& sp=rt.dw.sprites[index];
            double a=(sp.marginLeft-sp.originX)*i->imageXscale;
            double b=(sp.marginRight+1-sp.originX)*i->imageXscale;
            if(i->x+std::min(a,b)>=bounds.right || i->x+std::max(a,b)<=bounds.left) return false;
            a=(sp.marginTop-sp.originY)*i->imageYscale;
            b=(sp.marginBottom+1-sp.originY)*i->imageYscale;
            if(i->y+std::min(a,b)>=bounds.bottom || i->y+std::max(a,b)<=bounds.top) return false;
        }
        return rt.instancesCollide(self,x,y,i);
    }
};
}
