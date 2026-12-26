// Native field owner. Included inside navigation.cpp alongside the movement hooks.
struct HeldDirection {
    int x=0,y=0;
    bool stick=false;
    unsigned overlap=0;
    bool active() const {return x || y;}
};
HeldDirection heldDirection;
Point overlapOrigin{}; // Player pose when the current digital diagonal began.
bool slideHook=false;
nav::SlideCapture slide;
struct MovementBlock {
    Point position,direction;
    HeldDirection held;
    bool released=false,turned=false;
    double excludedForward=0,lateralOrigin=0;
    nav::SlideContacts slides{};
};
std::optional<MovementBlock> manualBlock;
constexpr double halfOctantCos=.9238795325112867; // 22.5 degrees
constexpr unsigned digitalOverlapFrames=8; // About 267 ms at 30 input updates per second.
bool turnedFrom(const HeldDirection& prior,const HeldDirection& current=heldDirection) {
    if(prior.x==current.x && prior.y==current.y) return false;
    const double dot=double(prior.x)*current.x+double(prior.y)*current.y;
    return dot<std::hypot(prior.x,prior.y)*std::hypot(current.x,current.y)*halfOctantCos;
}
// Collision can report a pinned actor's corrections as accepted travel on
// every update of a hold. Compare where the actor went across the last
// updates with the distance it asked for. A bounce stays inside that share.
// A measured bounce reached 0.51 units at full request. Wider bounces
// need a longer window to distinguish them from steady travel.
constexpr unsigned pinnedWindows[]={8,16,32}; // About 0.27, 0.53 and 1.07 s at 30 movement updates per second.
constexpr unsigned pinnedHistory=32;
constexpr double pinnedShare=.05;
// One free run update covers 1.9. A lift after less net travel than this
// still belongs to the refused diagonal.
constexpr double foldTravel=.6;
struct PinnedHold {
    HeldDirection held{};
    Point start[pinnedHistory]{};
    double request[pinnedHistory]{};
    unsigned count=0;

    bool update(const Event& e,Point player,double requested,bool manual) {
        if(!manual || !heldDirection.active() || !e.before[1] || !(requested>.05)) {
            count=0;
            return false;
        }
        if(!count || turnedFrom(held)) {count=0;held=heldDirection;}
        start[count%pinnedHistory]={e.values[0],e.values[1],e.values[2]};
        request[count%pinnedHistory]=requested;
        ++count;
        for(unsigned window:pinnedWindows) {
            if(count<window) break;
            const auto& origin=start[(count-window)%pinnedHistory];
            double asked=0,extent=distanceXZ(player,origin);
            for(unsigned i=1;i<=window;++i) {
                const auto at=(count-i)%pinnedHistory;
                asked+=request[at];
                extent=std::max(extent,distanceXZ(start[at],origin));
            }
            if(extent<asked*pinnedShare) return true;
        }
        return false;
    }
};
PinnedHold pinnedHold;
// The native aggregate sees both keyboard bindings and the D-pad. Observe
// releases here even when there is no movement call between two presses.
void fieldMovementInput(Event&) {
    if(!nativeGameThread()) return;
    uint16_t held=0;
    if(!copy(address(pedestal_rva::Held),&held,sizeof(held))) return;
    const unsigned bits=held>>12; // Up, Right, Down, Left.
    int x=0,y=0;
    if(!fieldMovementStick(x,y) && !bits && heldDirection.stick) return;
    const auto previous=heldDirection;
    // Use the manual takeover threshold to start, half for a clear release.
    const int threshold=heldDirection.stick?2500:5000;
    if(std::abs(x)>=threshold || std::abs(y)>=threshold) heldDirection={x,y,true};
    else heldDirection={int((bits>>1)&1)-int((bits>>3)&1),int(bits&1)-int((bits>>2)&1)};
    // Count from the key change, not from an eventual collision. A long
    // diagonal approach must allow a new turn immediately on reaching a wall.
    if(!heldDirection.stick && heldDirection.x && heldDirection.y) {
        if(previous.x!=heldDirection.x || previous.y!=heldDirection.y) {
            heldDirection.overlap=digitalOverlapFrames;
            overlapOrigin=playerPosition();
        } else if(previous.overlap) heldDirection.overlap=previous.overlap-1;
    }
    // A release ends the push even when no movement update runs before the next press.
    if(!heldDirection.active()) pinnedHold.count=0;
    if(!manualBlock || !manualBlock->held.active()) return;
    if(!heldDirection.active()) {
        if(!previous.active()) return;
        manualBlock->released=true;
        return;
    }
    if(manualBlock->released || manualBlock->turned) return;
    // Overlapping keys can give several diagonal field updates before one
    // key lifts. The diagonal already spoke for this turn. Jitter against
    // the wall is not travel, so measure from where the diagonal began.
    const bool lift=!previous.stick && previous.x && previous.y && !heldDirection.stick &&
        (!heldDirection.x || !heldDirection.y) && (heldDirection.x==previous.x || heldDirection.y==previous.y);
    if(previous.overlap && lift &&
        (manualBlock->slides.hits || distanceXZ(playerPosition(),overlapOrigin)<foldTravel)) {
        manualBlock->held=heldDirection;
        return;
    }
    // The two key-ups can straddle one poll. Keep the diagonal latched
    // until the next input sample confirms a cardinal or a full release.
    if(lift && slideHook) return;
    // A player can probe along a wall and turn back before the next refusal.
    manualBlock->turned=turnedFrom(manualBlock->held);
}
enum class Contact {Same,First,Press,Turn,RequestedTurn,Forward,Edge};
Contact manualContact(MovementBlock& block,Point player,const Event& e,double requested,bool refused,bool native) {
    if(refused && heldDirection.active()) {
        if(block.released || !block.held.active()) return Contact::Press;
        if(block.turned) {
            // A direct digital reversal still sends decaying requests into
            // the old wall. Wait for the mover to change direction or wall.
            if(native && !heldDirection.stick && !block.held.stick &&
                heldDirection.x==-block.held.x && heldDirection.y==-block.held.y &&
                block.direction.x*e.values[3]+block.direction.z*e.values[4]>0 &&
                !slide.contacts.newEdge(block.slides,true)) return Contact::Same;
            return Contact::Turn;
        }
    }
    // A slide can travel arbitrarily far along a wall. Follow its local
    // seams so a long curve and either side of a retry stay one contact.
    if(native) {
        if(!refused) return Contact::Same;
        // A failed vertex read still proves contact. Learn its identity
        // silently once readable instead of announcing the hit twice.
        if((!block.slides.hits || block.slides.known()) && slide.contacts.newEdge(block.slides,true))
            return Contact::Edge;
        if(slide.contacts.newEdge(block.slides)) block.slides=slide.contacts;
        return Contact::Same;
    }
    auto& axis=block.direction;
    const double rx=e.values[3],rz=e.values[4];
    // A camera-relative hold can acquire a new world axis. Count the first
    // free stride, but never infer a cut from a refused or deflected request.
    if(!refused && block.held.active() && !block.released && !block.turned && requested>.05 &&
        axis.x*rx+axis.z*rz<requested*halfOctantCos) {
        const double mx=player.x-e.values[0],mz=player.z-e.values[2];
        const double along=(mx*rx+mz*rz)/requested;
        if(along>=requested*.5 && along>=std::hypot(mx,mz)*halfOctantCos) {
            axis={rx/requested,0,rz/requested};
            const double x=e.values[0]-block.position.x,z=e.values[2]-block.position.z;
            block.excludedForward=x*axis.x+z*axis.z;
            block.lateralOrigin=x*axis.z-z*axis.x;
        }
    }
    const double dx=player.x-block.position.x,dz=player.z-block.position.z;
    const double forward=dx*axis.x+dz*axis.z,lateral=dx*axis.z-dz*axis.x;
    // Even a shallow slide can travel far along the requested axis.
    // Restart the measurement outside the pose tolerance, but never lower
    // the forward baseline for collision push-back.
    if(std::abs(lateral-block.lateralOrigin)>.1) {
        block.lateralOrigin=lateral;
        block.excludedForward=std::max(block.excludedForward,forward);
    }
    if(!refused) return Contact::Same;
    if(!heldDirection.active()) {
        if(block.held.active()) return Contact::Same; // Coasting after a release.
        if(axis.x*e.values[3]+axis.z*e.values[4]<requested*halfOctantCos) return Contact::RequestedTurn;
    }
    // Test at the next refusal, after a ledge bounce can return to its
    // starting point. Require at least a tenth of a spoken step in free travel.
    // A reversal may change the axis twice in one bounce. The original
    // contact still has to be behind us by a meaningful distance.
    constexpr double travel=UnitsPerStep*.1;
    if(forward-block.excludedForward>=travel && distanceXZ(player,block.position)>=travel) return Contact::Forward;
    block.excludedForward=std::max(block.excludedForward,forward);
    return Contact::Same;
}
#if defined(FFX_DEV_UTILITIES) || defined(FFX_READER_TEST)
void traceSlide(const Event& e,Point player,unsigned flags,Contact contact) {
    const auto hits=slide.contacts.hits;
    if(!logCaptureHandler.load() || (!hits && !e.before[3] && !heldDirection.active())) return;
    const auto* changed=contact==Contact::Edge?slide.contacts.newEdge(manualBlock->slides,true):nullptr;
    const auto edge=changed?*changed:hits?slide.contacts.edges[0]:nav::SlideEdge{};
    recordLog("producer=navigation-blocked event=slide hits=%u corner=%d request=%.3f,%.3f delta=%.3f,%.3f "
        "edge=%d,%d,%d/%d,%d,%d s=%.6f flagsBefore=0x%x flagsAfter=0x%x collisionMode=%u",
        hits,hits==4,e.values[3],e.values[4],player.x-e.values[0],player.z-e.values[2],
        edge.a[0],edge.a[1],edge.a[2],edge.b[0],edge.b[1],edge.b[2],read<float>(address(0xf01a50)),
        static_cast<unsigned>(e.before[2]),flags,read<unsigned>(address(slide_rva::CollisionMode)));
}
#endif
void resetMovementContact() {
    heldDirection={};overlapOrigin={};pinnedHold={};slide={};manualBlock.reset();
}

bool manualMovementBlocked(const Event& e,Point player,double requested,bool obstructed) {
    const auto flags=slideHook?read<unsigned>(static_cast<uintptr_t>(e.before[0])+0x194):0;
    // A push is applied inside the mover. Prefer any actual edge hit,
    // including one on the second pass, to the actor displacement.
    // Bit 0x20 can outlast the push. A free step with the requested pose
    // provides no actor correction and must not feed the pinned history.
    const bool npc=slideHook && !slide.contacts.hits && (flags&0x20) &&
        (player.x!=e.values[0]+e.values[3] || player.z!=e.values[2]+e.values[4]);
    const bool native=slideHook && !npc;
    const bool manual=!slideHook || heldDirection.active();
    const bool pinned=pinnedHold.update(e,player,requested,manual && !native);
    const bool hit=native && manual && e.before[1] && slide.contacts.hits;
    const bool refused=hit || (manual && !native && obstructed) || pinned;
    const auto contact=manualBlock?manualContact(*manualBlock,player,e,requested,refused,native):Contact::First;
#if defined(FFX_DEV_UTILITIES) || defined(FFX_READER_TEST)
    if(slideHook) traceSlide(e,player,flags,contact);
#endif
    if(!refused || contact==Contact::Same || nativeFieldControlReason()) return false;
    const Point axis=requested>0?Point{e.values[3]/requested,0,e.values[4]/requested}:Point{};
    MovementBlock next{player,axis,heldDirection};
    if(hit) {
        next.slides=slide.contacts;
        if(contact==Contact::Edge) next.slides.rememberCorner(manualBlock->slides);
    }
    manualBlock=next;
    return true;
}
