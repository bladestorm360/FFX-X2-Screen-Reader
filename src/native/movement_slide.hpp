#pragma once
#include "events.hpp"
#include "profile.hpp"

namespace ffx::nav {
struct SlideEdge {
    using Vertex=std::array<int16_t,3>;
    Vertex a{},b{};
    bool known() const {return a!=b;}
    bool same(const SlideEdge& other) const {
        return (a==other.a && b==other.b) || (a==other.b && b==other.a);
    }
    bool joins(const SlideEdge& other) const {
        return a==other.a || a==other.b || b==other.a || b==other.b;
    }
    bool continues(const SlideEdge& other) const {
        if(same(other)) return true;
        // Compare rays pointing away from an exact shared XYZ endpoint.
        // The courtyard bends by up to 39 degrees per seam. Fold up to
        // one octant in XZ, leaving a sharp corner as a different wall.
        if(!joins(other)) return false;
        const bool atA=a==other.a || a==other.b;
        const auto& joint=atA?a:b;
        const auto& from=atA?b:a;
        const auto& to=joint==other.a?other.b:other.a;
        const int64_t x=from[0]-joint[0],z=from[2]-joint[2];
        const int64_t u=to[0]-joint[0],v=to[2]-joint[2];
        const auto dot=x*u+z*v,cross=x*v-z*u;
        return dot<0 && cross>=dot && cross<=-dot;
    }
};

// Up to four refusals per map move. An actor push can cause a second
// pass. Remember both sides of a corner independently of retry order.
struct SlideContacts {
    std::array<SlideEdge,8> edges{};
    unsigned hits=0;

    bool contains(const SlideEdge& edge,bool foldSeams) const {
        for(unsigned i=0;i<hits;++i)
            if(foldSeams?edges[i].continues(edge):edges[i].same(edge)) return true;
        return false;
    }
    bool known() const {
        for(unsigned i=0;i<hits;++i) if(edges[i].known()) return true;
        return false;
    }
    const SlideEdge* newEdge(const SlideContacts& previous,bool foldSeams=false) const {
        for(unsigned i=0;i<hits;++i)
            if(edges[i].known() && !previous.contains(edges[i],foldSeams)) return &edges[i];
        return nullptr;
    }
    // A sharp corner can report its two faces on separate moves before
    // retrying both together. Keep the other face in the latch only.
    void rememberCorner(const SlideContacts& previous) {
        if(hits!=1) return;
        for(unsigned i=0;i<previous.hits;++i) {
            const auto& side=previous.edges[i];
            if(side.known() && edges[0].joins(side)) {edges[hits++]=side;return;}
        }
    }
};

// Only the movement owner uses this scratch space. The game overwrites
// the two pointers on any actor's next refusal, even within the same pass.
struct SlideCapture {
    uintptr_t player=0;
    SlideContacts contacts{};

    void enter(const Event& e) {
        if(!player || e.parentRva!=0x43d3b0 || e.args[0]!=player+0x3c ||
            contacts.hits>=contacts.edges.size()) return;
        auto& edge=contacts.edges[contacts.hits++];
        uintptr_t vertices[2]{};
        if(!copy(address(slide_rva::VertexPointers),vertices,sizeof(vertices)) ||
            !copy(vertices[0],edge.a.data(),sizeof(edge.a)) ||
            !copy(vertices[1],edge.b.data(),sizeof(edge.b))) edge={};
    }
};
}
