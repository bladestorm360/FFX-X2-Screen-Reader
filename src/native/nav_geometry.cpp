#include "navigation.hpp"
#include "floor_panels.hpp"
#include "navigation_cancel.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace ffx {
namespace {
bool contains(const Triangle& t, Point p, double tolerance) {
    if (!t.valid) return false;
    const double ax = t.points[2].x - t.points[0].x, az = t.points[2].z - t.points[0].z;
    const double bx = t.points[1].x - t.points[0].x, bz = t.points[1].z - t.points[0].z;
    const double cx = p.x - t.points[0].x, cz = p.z - t.points[0].z;
    const double aa = ax * ax + az * az, ab = ax * bx + az * bz, ac = ax * cx + az * cz;
    const double bb = bx * bx + bz * bz, bc = bx * cx + bz * cz, determinant = aa * bb - ab * ab;
    if (std::abs(determinant) < .0001) return false;
    const double u = (bb * ac - ab * bc) / determinant, v = (aa * bc - ab * ac) / determinant;
    return u >= -tolerance && v >= -tolerance && u + v <= 1 + tolerance;
}
bool walkable(const Triangle& t) { return t.valid && (t.collision == 0 || t.collision == 2); }
double floorHeight(const Triangle& t, Point p) {
    const auto& a = t.points[0]; const auto& b = t.points[1]; const auto& c = t.points[2];
    const double determinant = (b.z-c.z)*(a.x-c.x)+(c.x-b.x)*(a.z-c.z);
    if (std::abs(determinant)<.0001) return t.center.y;
    const double u = ((b.z-c.z)*(p.x-c.x)+(c.x-b.x)*(p.z-c.z))/determinant;
    const double v = ((c.z-a.z)*(p.x-c.x)+(a.x-c.x)*(p.z-c.z))/determinant;
    return u*a.y+v*b.y+(1-u-v)*c.y;
}
// Smoothing probes many rejected shortcuts on winding maps. A full floor scan
// for each probe made one ordinary route consume hundreds of milliseconds.
// This temporary, balanced X/Z hierarchy only selects candidate triangles;
// the exact clipping/height/event tests below remain the passability authority.
// It borrows this owned mesh only for one smooth() call, never a native pointer.
class VisibilityIndex {
    struct Bounds {double minX,maxX,minZ,maxZ;};
public:
    struct Row {const Triangle* triangle;double determinant;Bounds bounds;};
    struct Work {double begin,end;unsigned node;};
private:
    struct Node {Bounds bounds;unsigned begin=0,end=0,left=0,right=0;};
    std::vector<Row> rows,unbounded;
    std::vector<Node> nodes;
    static Bounds merged(Bounds a,Bounds b) {
        return {std::min(a.minX,b.minX),std::max(a.maxX,b.maxX),std::min(a.minZ,b.minZ),std::max(a.maxZ,b.maxZ)};
    }
    static bool intersects(Bounds box,Point a,Point b,double& low) {
        low=0;double high=1;
        const auto axis=[&](double from,double to,double minimum,double maximum) {
            const double delta=to-from;
            if(delta==0) return from>=minimum && from<=maximum;
            const double first=(minimum-from)/delta,last=(maximum-from)/delta;
            low=std::max(low,std::min(first,last));high=std::min(high,std::max(first,last));
            return low<=high;
        };
        return axis(a.x,b.x,box.minX,box.maxX) && axis(a.z,b.z,box.minZ,box.maxZ);
    }
    unsigned build(unsigned begin,unsigned end) {
        nav::checkComputation();
        const unsigned at=static_cast<unsigned>(nodes.size());nodes.push_back({rows[begin].bounds,begin,end});
        for(unsigned i=begin+1;i<end;++i) {nav::checkComputation();nodes[at].bounds=merged(nodes[at].bounds,rows[i].bounds);}
        if(end-begin<=8) return at;
        const auto box=nodes[at].bounds;const bool x=box.maxX-box.minX>=box.maxZ-box.minZ;
        const unsigned middle=begin+(end-begin)/2;
        std::nth_element(rows.begin()+begin,rows.begin()+middle,rows.begin()+end,[x](const Row& a,const Row& b) {
            nav::checkComputation();return x?a.bounds.minX+a.bounds.maxX<b.bounds.minX+b.bounds.maxX:
                a.bounds.minZ+a.bounds.maxZ<b.bounds.minZ+b.bounds.maxZ;
        });
        const auto left=build(begin,middle),right=build(middle,end);
        nodes[at].left=left;nodes[at].right=right;return at;
    }
public:
    explicit VisibilityIndex(const Mesh& mesh) {
        rows.reserve(mesh.triangles.size());
        for(const auto& triangle:mesh.triangles) {
            nav::checkComputation();if(!walkable(triangle)) continue;
            const auto p=triangle.points[0],q=triangle.points[1],r=triangle.points[2];
            const double first=(q.z-r.z)*(p.x-r.x),second=(r.x-q.x)*(p.z-r.z),determinant=first+second;
            if(std::abs(determinant)<.0001) continue;
            Bounds box{std::min({p.x,q.x,r.x}),std::max({p.x,q.x,r.x}),std::min({p.z,q.z,r.z}),std::max({p.z,q.z,r.z})};
            // Near-parallel barycentric clipping admits up to 1.1e-6 beyond
            // each coordinate. Widen the candidate box conservatively; it
            // never grants a route. Ill-conditioned/nonfinite rows bypass the
            // index altogether so it cannot replace their original decision.
            const double marginX=(box.maxX-box.minX+1)*.00001,marginZ=(box.maxZ-box.minZ+1)*.00001;
            box.minX-=marginX;box.maxX+=marginX;box.minZ-=marginZ;box.maxZ+=marginZ;
            Row row{&triangle,determinant,box};
            if(!std::isfinite(determinant) || !std::isfinite(box.minX) || !std::isfinite(box.maxX) ||
                !std::isfinite(box.minZ) || !std::isfinite(box.maxZ) || std::abs(first)+std::abs(second)>std::abs(determinant)*1e8)
                unbounded.push_back(row);
            else rows.push_back(row);
        }
        // Balanced median splits keep recursion logarithmic (at most sixteen
        // levels for the native 32767-triangle transport). Storage is O(floor).
        if(!rows.empty()) {nodes.reserve(rows.size());build(0,static_cast<unsigned>(rows.size()));}
    }
    template<class Clip> bool covered(Point a,Point b,const Clip& clip,std::vector<Work>& work,double* coverage=nullptr) const {
        work.clear();
        constexpr unsigned Interval=std::numeric_limits<unsigned>::max();
        const auto later=[](const Work& x,const Work& y) {return x.begin>y.begin;};
        const auto push=[&](Work item) {work.push_back(item);std::push_heap(work.begin(),work.end(),later);};
        const auto consume=[&](const Row& row) {
            nav::checkComputation();double low=0,high=1;
            if(clip(row,low,high)) push({std::max(0.0,low),std::min(1.0,high),Interval});
        };
        const auto pushNode=[&](unsigned at) {double low;if(intersects(nodes[at].bounds,a,b,low)) push({low,0,at});};
        if(!std::isfinite(a.x) || !std::isfinite(a.z) || !std::isfinite(b.x) || !std::isfinite(b.z)) {
            for(const auto& row:rows) consume(row);
        } else if(!nodes.empty()) pushNode(0);
        for(const auto& row:unbounded) consume(row);
        double reached=0;
        if(coverage) *coverage=0;
        while(!work.empty()) {
            nav::checkComputation();
            // Node entry is a conservative lower bound on every interval it
            // can contain. Visit near-to-far and stop at the first proved gap;
            // rejected long shortcuts need not inspect their distant floors.
            if(work.front().begin>reached+.000001) return false;
            std::pop_heap(work.begin(),work.end(),later);const auto item=work.back();work.pop_back();
            if(item.node==Interval) {
                reached=std::max(reached,item.end);if(coverage) *coverage=reached;
                if(reached>=1-.000001) return true;
            } else {
                const auto& node=nodes[item.node];
                if(node.left) {pushNode(node.left);pushNode(node.right);}
                else for(unsigned i=node.begin;i<node.end;++i) {
                    double low;if(intersects(rows[i].bounds,a,b,low)) consume(rows[i]);
                }
            }
        }
        return false;
    }
};
bool lineOfSight(const Mesh& mesh,const VisibilityIndex& index,Point a,Point b,std::vector<VisibilityIndex::Work>& work,double* coverage=nullptr) {
    if(!routeSegmentAllowed(mesh,a,b)) return false;
    // Cover the complete segment with clipped triangle intervals. Sampling
    // every five units can skip a narrow wall or gap between two sample points.
    return index.covered(a,b,[&](const VisibilityIndex::Row& row,double& low,double& high) {
        const auto& t=*row.triangle;
        const auto p=t.points[0],q=t.points[1],r=t.points[2];
        const double determinant=row.determinant;
        auto coordinates=[&](Point point) {
            const double u=((q.z-r.z)*(point.x-r.x)+(r.x-q.x)*(point.z-r.z))/determinant;
            const double v=((r.z-p.z)*(point.x-r.x)+(p.x-r.x)*(point.z-r.z))/determinant;
            return std::array<double,3>{u,v,1-u-v};
        };
        const auto first=coordinates(a),last=coordinates(b);
        auto clip=[&](double start,double finish) {
            const double change=finish-start;
            if(std::abs(change)<.0000001) { if(start<-.000001) high=-1; }
            else if(change>0) low=std::max(low,-start/change);
            else high=std::min(high,-start/change);
        };
        for(unsigned i=0;i<3;++i) clip(first[i],last[i]);
        if(!mesh.fixedHeight) {
            const double startHeight=floorHeight(t,a)-a.y,endHeight=floorHeight(t,b)-b.y;
            clip(8-startHeight,8-endHeight); clip(8+startHeight,8+endHeight);
        }
        return low<=high && high>=0 && low<=1;
    },work,coverage);
}
}
double distanceXZ(Point a, Point b) { return std::hypot(a.x - b.x, a.z - b.z); }
bool routeSegmentAllowed(const Mesh& mesh,Point from,Point to) {
    if(!mesh.events.ready || mesh.events.count>mesh.events.rows.size()) return false;
    for(unsigned i=0;i<mesh.events.count;++i) {
        const auto& e=mesh.events.rows[i];const double x=e.b.x-e.a.x,z=e.b.z-e.a.z,length=std::hypot(x,z);
        if(length<.001) return false;
        const auto side=[&](Point p) {return (x*(p.z-e.a.z)-z*(p.x-e.a.x))/length;};
        const double landing=side(e.landing),a=side(from)*(landing>=0?1:-1),b=side(to)*(landing>=0?1:-1);
        if(a<-.000001 || b>=-.000001 || a-b<.000001) continue;
        const double t=a/(a-b),px=from.x+t*(to.x-from.x),pz=from.z+t*(to.z-from.z);
        const double along=((px-e.a.x)*x+(pz-e.a.z)*z)/length;
        if(along<-.25 || along>length+.25) continue;
        const double edgeY=e.a.y+std::clamp(along/length,0.0,1.0)*(e.b.y-e.a.y);
        const double y=from.y+t*(to.y-from.y);
        if(e.height>0 && std::abs(y-edgeY)>=e.height) continue;
        return false;
    }
    return true;
}
bool routeEdgeAllowed(const Mesh& mesh,int from,int to,Point portal,const Point* origin) {
    return routeSegmentAllowed(mesh,origin?*origin:mesh.triangles[from].center,portal) &&
        routeSegmentAllowed(mesh,portal,mesh.triangles[to].center);
}
int findTriangle(const Mesh& mesh, Point p) {
    nav::checkComputation();
    if(!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return -1;
    if(mesh.openPlane) return 0;
    if(mesh.playerTriangle>=0 && static_cast<size_t>(mesh.playerTriangle)<mesh.triangles.size() &&
        distanceXZ(mesh.player,p)<.001 && (mesh.fixedHeight || std::abs(mesh.player.y-p.y)<.001) &&
        walkable(mesh.triangles[mesh.playerTriangle]) && contains(mesh.triangles[mesh.playerTriangle],p,.000001))
        return mesh.playerTriangle;
    double height = 1e18; int contained = -1;
    for (unsigned i = 0; i < mesh.triangles.size(); ++i) {
        nav::checkComputation();if(!walkable(mesh.triangles[i]) || !contains(mesh.triangles[i],p,.000001)) continue;
        const auto difference = std::abs(floorHeight(mesh.triangles[i],p)-p.y);
        if (difference<height) { height=difference; contained=static_cast<int>(i); }
    }
    if (contained>=0 && (mesh.fixedHeight || height<25)) return contained;
    double best = 33.39*33.39; int result = -1;
    for (unsigned i = 0; i < mesh.triangles.size(); ++i) {
        nav::checkComputation();if(!walkable(mesh.triangles[i])) continue;
        const auto& triangle=mesh.triangles[i];
        for(unsigned edge=0;edge<3;++edge) {
            const Point a=triangle.points[edge],b=triangle.points[(edge+1)%3];
            const double dx=b.x-a.x,dz=b.z-a.z,length=dx*dx+dz*dz;
            if(length<.0001) continue;
            const double fraction=std::clamp(((p.x-a.x)*dx+(p.z-a.z)*dz)/length,0.0,1.0);
            const Point closest{a.x+fraction*dx,a.y+fraction*(b.y-a.y),a.z+fraction*dz};
            if(!mesh.fixedHeight && std::abs(closest.y-p.y)>25) continue;
            const double d=distanceXZ(closest,p);
            if(d*d<best) { best=d*d; result=static_cast<int>(i); }
        }
    }
    return result;
}
bool nearWalkable(const Mesh& mesh, Point p, double threshold) {
    for (const auto& t : mesh.triangles) {
        nav::checkComputation();if(!walkable(t)) continue;
        if(!mesh.fixedHeight && std::abs(floorHeight(t,p)-p.y)>25) continue;
        double minX = t.points[0].x, maxX = minX, minZ = t.points[0].z, maxZ = minZ;
        for (const auto& v : t.points) { minX = std::min(minX, v.x); maxX = std::max(maxX, v.x); minZ = std::min(minZ, v.z); maxZ = std::max(maxZ, v.z); }
        if (p.x < minX - 3 || p.x > maxX + 3 || p.z < minZ - 3 || p.z > maxZ + 3) continue;
        if (contains(t, p, .02)) return true;
        for (unsigned i = 0; i < 3; ++i) {
            const auto a = t.points[i], b = t.points[(i + 1) % 3];
            const double dx = b.x - a.x, dz = b.z - a.z, length = dx * dx + dz * dz;
            if (length < .0001) continue;
            const double fraction = std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / length, 0.0, 1.0);
            const double ex = p.x - (a.x + dx * fraction), ez = p.z - (a.z + dz * fraction);
            if (ex * ex + ez * ez <= threshold) return true;
        }
    }
    return false;
}
static bool portalEdge(const Triangle& a,const Triangle& b,Point& first,Point& second) {
    // Every graph traversal tests neighbouring edges. Most vertex pairs are
    // identical or differ by a whole floor unit. Reserve hypot for seams
    // close on both axes, where the radial tolerance decides the result.
    const auto sameXZ=[](const Point& p,const Point& q) {
        const double dx=p.x-q.x,dz=p.z-q.z;
        return std::abs(dx)<.000001 && std::abs(dz)<.000001 &&
            (dx==0 || dz==0 || std::hypot(dx,dz)<.000001);
    };
    std::array<unsigned,3> shared{}; unsigned count=0;
    for(unsigned j=0;j<3;++j) for(unsigned k=0;k<3;++k) {
        const auto x=a.points[j],y=b.points[k];
        // The native neighbour table links physical edges. Distinct vertex
        // indices may hold identical coordinates at an exported seam.
        if(sameXZ(x,y) && std::abs(x.y-y.y)<.000001) {
            bool duplicate=false;
            for(unsigned i=0;i<count;++i) {
                const auto previous=a.points[shared[i]];
                if(sameXZ(previous,x) && std::abs(previous.y-x.y)<.000001) duplicate=true;
            }
            if(!duplicate) shared[count++]=j;
            break;
        }
    }
    // Native swimming adjacency includes vertical connector triangles. Their
    // projected duplicate vertices still form one physical edge, not three.
    if(count!=2) return false;
    first=a.points[shared[0]];second=a.points[shared[1]];
    return !sameXZ(first,second);
}
bool floorPortal(const Triangle& a,const Triangle& b,Point& midpoint) {
    Point x,y;if(!portalEdge(a,b,x,y)) return false;
    midpoint={(x.x+y.x)/2,(x.y+y.y)/2,(x.z+y.z)/2}; return true;
}
std::vector<int> path(const Mesh& mesh, int start, int end,bool requirePortal,const Point* origin) {
    nav::checkComputation();
    const int count = static_cast<int>(mesh.triangles.size());
    if (!mesh.events.ready || start < 0 || end < 0 || start >= count || end >= count) return {};
    if(!walkable(mesh.triangles[start]) || !walkable(mesh.triangles[end])) return {};
    if (start == end) return {start};
    std::vector<bool> closed(count, false);
    std::vector<double> g(count, std::numeric_limits<double>::infinity()), f = g;
    std::vector<int> from(count, -1);
    using Entry=std::pair<double,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    g[start] = 0; f[start] = distanceXZ(mesh.triangles[start].center, mesh.triangles[end].center);
    open.push({f[start],start});
    while(!open.empty()) {
        nav::checkComputation();
        int current=open.top().second; const double score=open.top().first; open.pop();
        if(closed[current] || score>f[current]) continue;
        if (current == end) {
            std::vector<int> result{current};
            while (from[current] >= 0) { current = from[current]; result.push_back(current); }
            std::reverse(result.begin(), result.end()); return result;
        }
        closed[current] = true;
        for (int next : mesh.triangles[current].neighbours) {
            if (next < 0 || next >= count || closed[next] || !walkable(mesh.triangles[next])) continue;
            Point portal;
            if(requirePortal && !floorPortal(mesh.triangles[current],mesh.triangles[next],portal)) continue;
            if(mesh.events.count && (!floorPortal(mesh.triangles[current],mesh.triangles[next],portal) || !routeEdgeAllowed(mesh,current,next,portal,current==start?origin:nullptr))) continue;
            const double cost = g[current] + distanceXZ(mesh.triangles[current].center, mesh.triangles[next].center);
            if (cost < g[next]) {
                from[next] = current; g[next] = cost;
                f[next] = cost + distanceXZ(mesh.triangles[next].center, mesh.triangles[end].center);
                open.push({f[next],next});
            }
        }
    }
    return {};
}
static Point panelCoordinates(const FloorPanel& panel,Point p) {
    const double x=p.x-panel.center.x,z=p.z-panel.center.z;
    return {x*panel.cosine-z*panel.sine,0,x*panel.sine+z*panel.cosine};
}
bool insidePanel(const FloorPanel& panel,Point p) {
    const auto local=panelCoordinates(panel,p);
    return std::abs(local.x)<panel.width && std::abs(local.z)<panel.depth;
}
// Clip the complete segment in the native rectangle's local coordinates.
bool touchesPanel(const FloorPanel& panel,Point a,Point b,double margin) {
    a=panelCoordinates(panel,a);b=panelCoordinates(panel,b);
    double low=0,high=1;
    const auto clip=[&](double start,double finish,double extent) {
        const double delta=finish-start;
        if(delta==0) return std::abs(start)<=extent;
        auto enter=(-extent-start)/delta,leave=(extent-start)/delta;
        if(enter>leave) std::swap(enter,leave);
        low=std::max(low,enter);high=std::min(high,leave);return low<=high;
    };
    return clip(a.x,b.x,panel.width+margin) && clip(a.z,b.z,panel.depth+margin);
}

// A capsule of this radius around the published segment stays outside every
// forbidden native rectangle. Compute on the preparation owner.
double panelLegCorridor(const FloorPanels& panels,unsigned exempt,Point a,Point b) {
    double clearance=64;
    for(unsigned i=0;i<panels.rows.size();++i) {
        if(!(panels.active&(1u<<i)) || exempt==i+57) continue;
        const auto& row=panels.rows[i];
        if(!touchesPanel(row,a,b,clearance)) continue;
        if(touchesPanel(row,a,b,0)) return 0;
        double low=0,high=clearance;
        for(unsigned j=0;j<12;++j) {
            const double mid=(low+high)*.5;
            if(touchesPanel(row,a,b,mid)) high=mid;else low=mid;
        }
        clearance=low;
    }
    return clearance;
}
std::vector<Point> panelSafeRoute(const Mesh& mesh,const Entity& target,const std::vector<Point>& base) {
    const auto& panels=mesh.panels;
    if(!panels.required) return {};
    if(!panelFactsUsable(panels,GetTickCount64())) return {};
    if(base.size()<2) return {};
    if(!mesh.events.ready) return {};
    unsigned forbidden=panels.active;
    if(target.panelLocal) {
        if(target.panelLocal<57 || target.panelLocal>83) return {};
        const unsigned i=target.panelLocal-57;
        const auto& targetPanel=panels.rows[i];
        if(!(forbidden&(1u<<i)) || target.worker!=targetPanel.worker ||
            !touchesPanel(targetPanel,base.back(),base.back(),-.25)) return {};
        forbidden&=~(1u<<i);
    }
    const auto clear=[&](Point a,Point b) {
        if(!std::isfinite(a.x) || !std::isfinite(a.z) || !std::isfinite(b.x) || !std::isfinite(b.z)) return false;
        for(unsigned i=0;i<panels.rows.size();++i)
            if((forbidden&(1u<<i)) && touchesPanel(panels.rows[i],a,b,panels.radius)) return false;
        return true;
    };
    bool direct=true;
    for(size_t i=1;i<base.size();++i) if(!clear(base[i-1],base[i])) {direct=false;break;}
    if(direct) return base;
    if(!clear(base.front(),base.front())) return {};
    if(!clear(base.back(),base.back())) return {};

    // Retain the base path's floor connectivity. New visibility edges must
    // pass both the panel test and the collision mesh's full segment test.
    // Do not replace a pedestal keep-out or scripted approach with a shortcut.
    if(target.zone.obstacleRadius>0 || target.zone.contactRadius>0) return {};
    const VisibilityIndex floor(mesh);std::vector<VisibilityIndex::Work> scratch;
    std::vector<Point> nodes=base;
    for(unsigned i=0;i<panels.rows.size();++i) if(forbidden&(1u<<i)) {
        const auto& r=panels.rows[i];
        // The walker accepts intermediate points within one unit.
        for(int x:{-1,1}) for(int z:{-1,1}) {
            const double u=x*(r.width+2*panels.radius+1),v=z*(r.depth+2*panels.radius+1);
            Point p{r.center.x+u*r.cosine+v*r.sine,r.center.y,r.center.z-u*r.sine+v*r.cosine};
            if(clear(p,p)) nodes.push_back(p);
        }
    }
    const auto goal=base.size()-1;
    std::vector<size_t> previous(nodes.size(),nodes.size());
    std::vector<double> costs(nodes.size(),std::numeric_limits<double>::infinity());
    std::vector<bool> visited(nodes.size());
    costs[0]=0;
    for(;;) {
        nav::checkComputation();
        size_t at=nodes.size();double best=std::numeric_limits<double>::infinity();
        for(size_t i=0;i<nodes.size();++i) if(!visited[i] && costs[i]<best) {best=costs[i];at=i;}
        if(at==nodes.size()) return {};
        if(at==goal) break;
        visited[at]=true;
        for(size_t i=1;i<nodes.size();++i) {
            const auto cost=best+distanceXZ(nodes[at],nodes[i]);
            if(visited[i] || cost>=costs[i] || !clear(nodes[at],nodes[i])) continue;
            if(!mesh.openPlane && !lineOfSight(mesh,floor,nodes[at],nodes[i],scratch)) continue;
            if(mesh.openPlane && !routeSegmentAllowed(mesh,nodes[at],nodes[i])) continue;
            costs[i]=cost;previous[i]=at;
        }
    }
    std::vector<Point> result;
    for(auto i=goal;i!=0;i=previous[i]) result.push_back(nodes[i]);
    result.push_back(base.front());std::reverse(result.begin(),result.end());return result;
}
// Projected visibility can join stacked decks wherever their eight-unit
// height bands overlap. On a change of level, require a shortcut to cross
// the actual shared floor edges in order. Otherwise retain the turn.
static bool followsRamp(const Mesh& mesh,const std::vector<int>& route,Point a,Point b,size_t i,size_t j) {
    const double x=b.x-a.x,z=b.z-a.z;
    double previous=0;
    for(size_t k=i;k+1<j;++k) {
        nav::checkComputation();
        Point p,q;
        if(!portalEdge(mesh.triangles[route[k]],mesh.triangles[route[k+1]],p,q)) return false;
        const double u=q.x-p.x,v=q.z-p.z,d=x*v-z*u;
        if(std::abs(d)<1e-8) return false;
        const double t=((p.x-a.x)*v-(p.z-a.z)*u)/d;
        const double side=((p.x-a.x)*z-(p.z-a.z)*x)/d;
        if(t<previous-.000001 || t>1.000001 || side<-.000001 || side>1.000001 ||
            std::abs(a.y+t*(b.y-a.y)-p.y-side*(q.y-p.y))>8) return false;
        previous=t;
    }
    return true;
}
static std::vector<Point> smoothPath(const Mesh& mesh,const std::vector<Point>& points,const std::vector<int>* ramp) {
    if(!mesh.events.ready) return {};
    for(size_t i=1;i<points.size();++i) if(!routeSegmentAllowed(mesh,points[i-1],points[i])) return {};
    if (points.size() <= 2) return points;
    const VisibilityIndex visibility(mesh);
    // Reuse only scratch capacity across probes. Every candidate still runs
    // the complete segment coverage proof; no sampled/grid shortcut is used.
    std::vector<VisibilityIndex::Work> intervals;
    std::vector<Point> out{points[0]};
    for (size_t i = 0; i < points.size() - 1;) {
        nav::checkComputation();
        size_t next = i + 1;
        // Bound the extra ordered portal proof on long ramps. Original portal
        // segments remain usable even when a longer shortcut is skipped.
        constexpr size_t MaxRampSpan=64;
        const auto last=ramp?std::min(points.size()-1,i+MaxRampSpan):points.size()-1;
        for (size_t j = last; j > i + 1; --j) if ((!ramp || followsRamp(mesh,*ramp,points[i],points[j],i,j)) &&
            lineOfSight(mesh,visibility,points[i],points[j],intervals)) { next = j; break; }
        out.push_back(points[next]); i = next;
    }
    return out;
}
#if FFX2_SUPPORT
bool routeLineClear(const Mesh& mesh,Point from,Point to,double& coverage) {
    coverage=0;
    if(!mesh.events.ready || !routeSegmentAllowed(mesh,from,to)) return false;
    if(mesh.openPlane) {coverage=1;return true;}
    const VisibilityIndex index(mesh);std::vector<VisibilityIndex::Work> work;
    return lineOfSight(mesh,index,from,to,work,&coverage);
}
#endif
std::vector<Point> smooth(const Mesh& mesh,const std::vector<Point>& points) {return smoothPath(mesh,points,nullptr);}
std::vector<Point> routePoints(const Mesh& mesh,Point start,Point end) {
    return routePoints(mesh,start,end,findTriangle(mesh,end));
}
std::vector<Point> routePoints(const Mesh& mesh,Point start,Point end,int endTriangle) {
    if(!mesh.events.ready) return {};
    if(mesh.openPlane) {
        if(!std::isfinite(start.x) || !std::isfinite(start.y) || !std::isfinite(start.z) ||
            !std::isfinite(end.x) || !std::isfinite(end.y) || !std::isfinite(end.z)) return {};
        end.y=mesh.fixedHeight?start.y:mesh.planeY; return {start,end};
    }
    const auto route=path(mesh,findTriangle(mesh,start),endTriangle,true,&start);
    if(route.empty()) return {};
    std::vector<Point> points{start};
    for(size_t i=0;i+1<route.size();++i) {
        nav::checkComputation();
        const auto& a=mesh.triangles[route[i]]; const auto& b=mesh.triangles[route[i+1]];
        Point portal; if(!floorPortal(a,b,portal)) return {};
        points.push_back(portal);
    }
    // Event targets just outside the floor end at the nearest boundary.
    const auto& triangle=mesh.triangles[route.back()];
    if(!contains(triangle,end,0)) {
        double best=1e18; Point projected=end;
        for(unsigned edge=0;edge<3;++edge) {
            const auto a=triangle.points[edge],b=triangle.points[(edge+1)%3];
            const double dx=b.x-a.x,dz=b.z-a.z,length=dx*dx+dz*dz; if(length<.0001) continue;
            const double fraction=std::clamp(((end.x-a.x)*dx+(end.z-a.z)*dz)/length,0.0,1.0);
            const Point candidate{a.x+fraction*dx,a.y+fraction*(b.y-a.y),a.z+fraction*dz};
            const double distance=distanceXZ(candidate,end);
            if(distance<best) { best=distance; projected=candidate; }
        }
        end=projected;
    } else end.y=floorHeight(triangle,end);
    points.push_back(end);
    // Native swimming X/Z follows this component independently of Y. A cached
    // projection must not lose its route when native buoyancy changes depth.
    if(mesh.fixedHeight) for(auto& point:points) point.y=start.y;
    const auto levels=std::minmax_element(points.begin(),points.end(),[](Point a,Point b){return a.y<b.y;});
    return smoothPath(mesh,points,levels.second->y-levels.first->y>8?&route:nullptr);
}
unsigned nearbyWalls(const Mesh& mesh,Point position,Point forward,Point right,double range) {
    unsigned walls=0;
    const Point rays[]={forward,{-right.x,0,-right.z},right,{-forward.x,0,-forward.z}};
    for(const auto& triangle:mesh.triangles) {
        nav::checkComputation();if(!walkable(triangle)) continue;
        double minX=triangle.points[0].x,maxX=minX,minZ=triangle.points[0].z,maxZ=minZ;
        for(const auto& point:triangle.points) {
            minX=std::min(minX,point.x); maxX=std::max(maxX,point.x);
            minZ=std::min(minZ,point.z); maxZ=std::max(maxZ,point.z);
        }
        if(position.x<minX-range || position.x>maxX+range || position.z<minZ-range || position.z>maxZ+range) continue;
        for(unsigned edge=0;edge<3;++edge) {
            const int neighbour=triangle.neighbours[edge];
            if(neighbour>=0 && neighbour<static_cast<int>(mesh.triangles.size()) && walkable(mesh.triangles[neighbour])) continue;
            const auto a=triangle.points[edge],b=triangle.points[(edge+1)%3];
            const double dx=b.x-a.x,dz=b.z-a.z;
            for(unsigned direction=0;direction<4;++direction) {
                const auto ray=rays[direction];
                const double determinant=ray.x*dz-ray.z*dx;
                if(std::abs(determinant)<.000001) continue;
                const double ax=a.x-position.x,az=a.z-position.z;
                const double distance=(ax*dz-az*dx)/determinant;
                const double fraction=(ax*ray.z-az*ray.x)/determinant;
                if(distance>=0 && distance<=range && fraction>=0 && fraction<=1 && (mesh.fixedHeight || std::abs(a.y+fraction*(b.y-a.y)-position.y)<8))
                    walls|=1u<<direction;
            }
        }
    }
    return walls;
}
}
