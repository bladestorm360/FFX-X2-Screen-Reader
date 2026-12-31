#pragma once
#include "ffx2_nav_walk_review.inc"

void movingTargets() {
    using namespace ffx;
    using namespace x2nav;
    cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
    ++epoch;automatic=true;focused=true;
    Event event;event.epoch=epoch;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto axis=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto actor=ptr(Actors)+0x910,worker=ptr(Workers),axes=target(Ffx2Only::FieldAxes);
    put(worker+0xb98+0xab,uint8_t{});
    const auto sample=[&] {put(axes,uint16_t{0x8080});tick(event);axis(event);};
    const auto begin=[&] {
        cancelWalk();put(actor+0xc,30.f);put(actor+0x14,0.f);put(worker+0x558,30.f);put(worker+0x560,0.f);
        put(ptr(Actors)+0xc,0.f);put(ptr(Actors)+0x14,0.f);
        put(target(Ffx2Only::FieldController)+0x218,0.f);put(target(Ffx2Only::FieldController)+0x220,0.f);
        put(actor,uint16_t{});put(target(Ffx2Only::FloorScale),1.f);
        tick(event);command(VK_OEM_3);command(VK_OEM_5);sample();packet.clear();spoken.clear();
    };
    const auto drift=[&](float x,float z) {
        put(actor+0xc,x);put(actor+0x14,z);put(worker+0x558,x);put(worker+0x560,z);
        sample();
    };
    const auto finishUpdate=[&] {
        check(!packet.empty(),"moving target submits an owned refresh packet");
        auto pending=packet;packet.clear();owner=false;prepare(header,pending);owner=true;
        sample();
    };
    begin();
    check(read<uint16_t>(axes)!=0x8080,"adopt the route before losing field control");
    put(target(Ffx2Only::ControlledActor),uintptr_t{0});sample();
    check(spoken.empty() && read<uint16_t>(axes)==0x8080,"a missing pose leaves the fresh pad sample alone");
    Sleep(300);
    put(target(Ffx2Only::ControlledActor),ptr(Actors));sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"the same active route steers again after a brief gap");
    put(target(Ffx2Only::ControlledActor),uintptr_t{0});sample();
    put(target(Ffx2Only::ControlledActor),actor);sample();
    check(spoken==L"Auto walk stopped. Field control changed." && read<uint16_t>(axes)==0x8080,
        "recovery on a different controlled actor cannot resume the route");
    put(target(Ffx2Only::ControlledActor),ptr(Actors));
    begin();drift(30.8f,0.f);
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,
        "0.8-unit NPC drift keeps walking while the worker refreshes its route");
    finishUpdate();check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"fresh same-target route continues silently");
    drift(30.8f,20.f);finishUpdate();
    check(read<uint8_t>(axes)<128,"worker route follows the new talk center instead of the original endpoint");
    drift(80.f,20.f);
    check(read<uint16_t>(axes)==0x8080 && spoken.find(L"destination or floor changed")!=spoken.npos,
        "far target jump stops before steering");
    sample();check(read<uint16_t>(axes)==0x8080,"far jump cancellation persists");

    begin();put(actor+0xc,30.8f);sample();finishUpdate();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"actor-only drift preserves a stationary native talk center");
    begin();drift(30.8f,0.f);const auto older=packet;const auto olderHeader=header;finishUpdate();
    drift(30.8f,20.f);owner=false;prepare(header,packet);prepare(olderHeader,older);owner=true;sample();
    check(read<uint8_t>(axes)<128,"an older same-request packet cannot overwrite the newer route offer");
    put(ptr(Actors)+0xc,27.f);put(ptr(Actors)+0x14,17.f);
    put(target(Ffx2Only::FieldController)+0x218,27.f);put(target(Ffx2Only::FieldController)+0x220,17.f);drift(31.3f,20.f);
    check(spoken.empty() && read<uint16_t>(axes)==0x8080,
        "arrival using the refreshed talk center begins neutral settling");
    check(waitForArrival([&] {sample();if(!packet.empty()) finishUpdate();}),"arrival uses the refreshed talk center after settling");

    begin();navigationCaptureAllowed=false;drift(30.8f,0.f);
    check(packet.empty() && spoken.empty(),"rejected refresh capture stays nonblocking");
    navigationCaptureAllowed=true;sample();finishUpdate();
    check(read<uint16_t>(axes)!=0x8080,"rejected capture retries the still-current target");

    begin();drift(30.8f,0.f);const auto cancelled=packet;const auto cancelledHeader=header;
    command(VK_OEM_5);owner=false;prepare(cancelledHeader,cancelled);owner=true;sample();
    check(read<uint16_t>(axes)==0x8080,"late target refresh cannot resurrect a cancelled walk");

    begin();drift(30.8f,0.f);put(actor,uint16_t{304});sample();
    check(read<uint16_t>(axes)==0x8080,"identity changes stop even while target refresh is pending");
    begin();drift(30.8f,0.f);put(target(Ffx2Only::FloorScale),2.f);sample();
    check(read<uint16_t>(axes)==0x8080,"floor changes stop even while target refresh is pending");
    begin();put(actor+0x10,1.f);sample();
    check(read<uint16_t>(axes)==0x8080,"target floor height changes still stop");put(actor+0x10,0.f);

    begin();drift(30.8f,0.f);put(axes,uint16_t{0x8028});axis(event);
    check(read<uint16_t>(axes)==0x8028,"manual movement cancels a pending target refresh without overwriting input");
    owner=false;prepare(header,packet);owner=true;sample();
    check(read<uint16_t>(axes)==0x8080,"manual cancellation survives the late worker result");
    begin();drift(30.8f,0.f);Sleep(100);sample();Sleep(100);sample();Sleep(80);sample();
    check(read<uint16_t>(axes)==0x8080 && spoken==L"Auto walk stopped. Destination update unavailable.",
        "a worker refresh older than 250 ms cannot keep steering");

    const auto sustained=[&](bool progress) {
        begin();
        for(unsigned i=0;i<21;++i) {
            drift(30.8f+.5f*i,0.f);
            check(!packet.empty(),"sustained motion requests a new route");
            const auto pending=packet;packet.clear();owner=false;prepare(header,pending);owner=true;
            Sleep(80);
            if(progress) put(ptr(Actors)+0xc,.05f*(i+1));
            sample();
            if(progress) check(spoken.empty() && read<uint16_t>(axes)!=0x8080,
                "sub-threshold player steps accumulate across continuous moving-target updates");
            else if(spoken==L"Auto walk stopped. Movement blocked.") return;
        }
        check(progress,"target movement alone cannot reset the blocked-player timeout");
    };
    sustained(true);sustained(false);

    const auto timed=[&](const char* label,float x,float z) {
        using Clock=std::chrono::steady_clock;
        const auto start=Clock::now();drift(x,z);const auto captured=Clock::now();
        Sleep(2);const auto ready=Clock::now();finishUpdate();const auto finished=Clock::now();
        check(read<uint16_t>(axes)!=0x8080 && spoken.empty(),"timed refresh produced usable steering");
        const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        std::printf("Moving NPC %s (ms): capture %.3f, queue %.3f, compute/adopt %.3f, total/data age %.3f\n",
            label,ms(start,captured),ms(captured,ready),ms(ready,finished),ms(start,finished));
    };
    begin();timed("cold",30.8f,0.f);timed("warm",31.6f,0.f);
    for(unsigned i=0;i<4;++i) timed("rapid",32.4f+.8f*i,0.f);
    // Large owned floor; native movement still copies only one target and pose.
    const auto triangles=ptr(0x500000),data=ptr(Root)+0x30;
    put(data+8,int16_t{2048});put(data+0xc,triangles);
    put(target(Ffx2Only::FloorCount),2048);put(target(Ffx2Only::FloorTriangles),triangles);
    for(unsigned i=0;i<2048;++i) put(triangles+16*i,RawNavigationTriangle{{0,1,2},{-1,-1,-1},0});
    begin();timed("2048 faces",30.8f,0.f);
    cancelWalk();automatic=false;
    movingTargetReview();
}
