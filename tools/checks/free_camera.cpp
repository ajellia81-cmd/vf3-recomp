#include "../../src/host/free_cam.h"
#include <cassert>
int main() {
    freecam::Cam f;
    video::Scene s;
    float sx=0, sy=0;
    assert(!f.apply(s,nullptr,1,sx,sy));
    video::Viewport v;
    v.full_screen=true;
    v.root_matrix=1;
    video::Model m;
    m.matrix=video::Mat4::identity();
    v.models.push_back(m); s.viewports.push_back(v);
    assert(f.apply(s,nullptr,1,sx,sy) && f.anchored);
    freecam::Step step;
    step.move[2]=1;
    f.step(step,0.05f);
    assert(f.p[2]<0);
    assert(f.apply(s,nullptr,1,sx,sy));
}
