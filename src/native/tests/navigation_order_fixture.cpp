#include "../kilika_exits.hpp"
#include "../navigation_order.hpp"
#include "../camera_direction.hpp"
#include "../intent_cancel_text.hpp"
#include "../route_text_cap.hpp"
#include <array>
#include <cstdio>
#include <string>
#include <cstdlib>

namespace {
void check(bool value,const char* message) {
    if(!value) {std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
ffx::Entity row(int id,double distance) {ffx::Entity e;e.actor=id;e.distance=distance;return e;}
// Replays ]/[ with unreachable rows hidden. Verdicts are matched to targets by position and exact
// facts, like requestOwnedReachability: a new order or any changed fact starts a fresh request with
// no committed verdicts. The jitter row's contact fact changes on every scan, as a push target's
// contact bounds follow the player's live body.
struct Replay {
    std::vector<ffx::Entity> world,entities;std::vector<std::pair<int,double>> targets;std::vector<int> spoken;std::vector<size_t> counts;std::vector<bool> verdict;
    bool committed=false;int selection=0,step=1,jitter=0;unsigned selected=0,lost=0,scans=0;
    static int id(const ffx::Entity& e) {return e.actor;}
    std::vector<const ffx::Entity*> rows() const {std::vector<const ffx::Entity*> r;for(const auto& e:entities) if(!e.unreachable) r.push_back(&e);return r;}
    bool keep() {const auto r=rows();selected=0;for(unsigned i=0;i<r.size();++i) if(r[i]->actor==selection) {selected=i;return true;}return false;}
    void request(bool preserve) {
        std::vector<std::pair<int,double>> ids;for(const auto& e:entities) ids.emplace_back(e.actor,e.zone.contactRadius);
        if(ids==targets) {for(size_t i=0;i<entities.size();++i) entities[i].unreachable=committed && verdict[i];return;}
        targets=ids;verdict.assign(ids.size(),false);committed=false;if(!preserve) for(auto& e:entities) e.unreachable=false;
    }
    void press(int delta) {
        auto found=world;++scans;for(auto& e:found) if(e.actor==jitter) e.zone.contactRadius=scans;
        ffx::nav::orderEntities(found,entities,id,selection!=0);
        ffx::nav::keepVerdicts(found,entities,id);entities=found;request(true);keep();
        const auto r=rows();selected=(selected+delta+static_cast<unsigned>(r.size()))%r.size();step=delta;selection=r[selected]->actor;spoken.push_back(selection);counts.push_back(r.size());
    }
    void settle(int blocked,int also=0) {
        if(!committed) {for(size_t i=0;i<targets.size();++i) verdict[i]=targets[i].first==blocked || (also && targets[i].first==also);committed=true;}
        for(size_t i=0;i<entities.size();++i) entities[i].unreachable=verdict[i];
        if(!selection || keep()) return;++lost;
        const int next=ffx::nav::rowAfterLoss(entities,selection,id,[](const ffx::Entity& e){return !e.unreachable;},step);
        selection=next<0?0:rows()[next]->actor;selected=next<0?0:next;if(selection) spoken.push_back(selection);
    }
};
unsigned said(const Replay& r,int id) {unsigned n=0;for(const int s:r.spoken) n+=s==id;return n;}
}
int main() {
    {
        static ffx::nav::Scene scene;
        scene.workers[0].part=scene.workers[1].part=0;
        scene.count=2;scene.workers[0].local=37;scene.workers[1].local=39;
        ffx::Entity door;door.worker=0;door.category=L"Exit";door.zone.shape=2;
        door.zone.valid=door.zone.crossing=true;door.zone.end.x=10;
        auto alias=door;alias.worker=1;
        const auto rows=[&] {
            std::vector<ffx::Entity> list{alias,door};
            ffx::nav::mergeKilikaDoor(scene,0,list,37,39);
            return list;
        };
        auto merged=rows();
        check(merged.size()==1 && merged.front().worker==0,"the guide exit survives an identical active line");
        alias.zone.end.x=11;check(rows().size()==2,"distinct doorway lines survive");alias.zone.end.x=10;
        alias.inactive=true;check(rows().size()==2,"an inactive alias is not proof of a duplicate");alias.inactive=false;
        scene.workers[1].part=1;check(rows().size()==2,"other script parts survive");
    }

    {
        struct Position {double x,y,z;};
        const Position before{1,0,2},after{1.5,0,2};
        check(ffx::nav::destinationMoving(7,before,100,7,after,120),"same actor at two fresh distinct poses is moving");
        check(!ffx::nav::destinationMoving(7,before,100,7,before,120),"snapshot age alone is not motion");
        check(!ffx::nav::destinationMoving(7,before,100,8,after,120),"different actor identity is not a motion sample");
        check(!ffx::nav::destinationMoving(7,before,100,7,after,1200),"stale pose is not current motion evidence");
        check(!ffx::nav::destinationMoving(7,before,100,7,after,100),"one copied sample cannot prove motion");
        check(ffx::nav::movingRouteText(L"north")==L"Auto walk unavailable: the destination is moving. Route: north",
            "moving target refusal explains the reason before giving manual directions");
    }
    using namespace ffx;
    const auto identity=[](const Entity& e){return e.actor;};
    std::vector<Entity> previous{row(1,1),row(2,2),row(3,3)};
    std::vector<Entity> found{row(3,1),row(2,2),row(1,3)};
    nav::orderEntities(found,previous,identity,true);
    check(found[0].actor==1 && found[1].actor==2 && found[2].actor==3,"movement preserves selected row's ordinal and neighbours");
    previous=found;found={row(5,.5),row(3,1),row(4,.2),row(1,3)};
    nav::orderEntities(found,previous,identity,true);
    check(found[0].actor==1 && found[1].actor==3 && found[2].actor==4 && found[3].actor==5,"gone row drops; new rows append by distance without reordering survivors");
    nav::orderEntities(found,previous,identity,false);
    check(found[0].actor==4 && found[1].actor==5 && found[2].actor==3 && found[3].actor==1,"explicit refresh or cleared selection restores distance order");
    found.clear();nav::orderEntities(found,previous,identity,true);check(found.empty(),"empty refresh stays empty");
    nav::CopiedCamera first{{1,0,0},{0,0,-1},true},next{{0,0,1},{1,0,0},true};
    check(nav::cameraCut(first,next),"ninety degree camera cut detected");
    next.forward={1,0,1};check(!nav::cameraCut(first,next),"exactly forty-five degrees is not a cut");
    next.forward={2,0,1};check(!nav::cameraCut(first,next),"normalization preserves gradual-pan threshold");
    next.forward={-1,0,0};check(nav::cameraCut(first,next),"opposite camera heading is a cut");
    next.valid=false;check(!nav::cameraCut(first,next),"invalid camera cannot trigger a cut");
    next.valid=true;next.forward={};check(!nav::cameraCut(first,next),"zero camera vector cannot trigger a cut");
    // Held order differs from distance order; ] lands on row 2, whose verdict then hides it.
    Replay ahead;ahead.world={row(1,.5),row(2,.7),row(3,2),row(4,3)};ahead.entities={row(3,2),row(2,.7),row(1,.5),row(4,3)};
    ahead.request(false);ahead.selection=3;
    for(int i=0;i<4;++i) {ahead.press(1);ahead.settle(2);}
    check(said(ahead,2)==1 && ahead.lost==1,"] does not return to a row hidden as unreachable");
    check(ahead.spoken.size()>1 && ahead.spoken[1]==1,"] loss selects the next reachable neighbour, not the first row");
    // [ wraps to the last row, the farthest target, whose verdict then hides it.
    Replay back;back.world={row(1,.5),row(3,2),row(4,3),row(2,14)};back.entities={row(3,2),row(1,.5),row(4,3),row(2,14)};
    back.request(false);back.selection=3;
    for(int i=0;i<4;++i) {back.press(-1);back.settle(2);}
    check(said(back,2)==1 && back.lost==1,"[ does not return to a row hidden as unreachable");
    check(back.spoken.size()>2 && back.spoken[1]==4 && back.spoken[2]==1,"[ loss selects the previous reachable neighbour and keeps moving back");
    // Verdicts are in and the player stands still, but one target's facts differ on every scan.
    // Each ] rescans; the rows hidden as unreachable must stay hidden and the count stable.
    Replay settled;settled.world={row(1,.5),row(2,.7),row(3,1),row(4,2),row(5,3),row(6,4)};settled.jitter=6;
    settled.entities=settled.world;settled.request(false);settled.settle(2,5);settled.selection=1;
    for(int i=0;i<5;++i) {settled.press(1);settled.settle(2,5);}
    check(!said(settled,2) && !said(settled,5),"] after committed verdicts never lands on a hidden row");
    check(settled.lost==0 && settled.counts==std::vector<size_t>(5,4),"] after committed verdicts keeps the reachable count");
    check(settled.spoken==std::vector<int>({3,4,6,1,3}),"] after committed verdicts steps through reachable rows in order");
    for(int i=0;i<3;++i) {settled.press(-1);settled.settle(2,5);}
    check(settled.spoken==std::vector<int>({3,4,6,1,3,1,6,4}) && settled.lost==0,"[ after committed verdicts steps back through reachable rows");
    // Toggling Hide unreachable changes which rows are visible, so the selected
    // entity's row number must be found again for the "N of M" readout.
    {
        std::vector<ffx::Entity> list{row(1,1),row(2,2),row(3,3),row(4,4),row(5,5)};list[1].unreachable=list[2].unreachable=true;
        const auto id=[](const ffx::Entity& e){return e.actor;};
        const auto all=[](const ffx::Entity&){return true;};const auto reachable=[](const ffx::Entity& e){return !e.unreachable;};
        check(ffx::nav::visibleRowOf(list,4,id,all)==3,"with every row shown the fourth destination is row 4 of 5");
        check(ffx::nav::visibleRowOf(list,4,id,reachable)==1,"hiding two unreachable rows makes the same destination row 2 of 3");
        check(ffx::nav::visibleRowOf(list,2,id,reachable)==-1,"a selected destination that becomes hidden has no visible row");
        check(ffx::nav::visibleRowOf(list,9,id,all)==-1,"a destination that left the list has no row");
    }
    // A message box or scripted scene is not a changed destination: say so. Losing focus, a menu,
    // the console or a battle are the player's own context changes and stay silent.
    {
        using ffx::nav::IntentRejection;using ffx::nav::intentCancelText;
        const std::wstring changed=intentCancelText(IntentRejection::Changed),message=intentCancelText(IntentRejection::Message)?intentCancelText(IntentRejection::Message):L"";
        check(changed.find(L"changed")!=std::wstring::npos,"a changed player, input or destination keeps the cancel message");
        check(message!=changed && message.find(L"message")!=std::wstring::npos,"a cancel caused by an open message says a message is open");
        check(intentCancelText(IntentRejection::Context)==nullptr,"a cancel caused by focus, menus, console or battle stays silent");
        // The scene capture accepts the actor-table fallback when the controlled-actor pointer is
        // outside the table, but the native start rejects that state every time. Refuse before
        // queueing an action that cannot run, and say why.
        const std::wstring refusal=ffx::nav::intentRefusalText(false)?ffx::nav::intentRefusalText(false):L"";
        check(refusal.find(L"controlled character")!=std::wstring::npos,"an observation without the controlled character refuses Auto walk before queueing it");
        check(ffx::nav::intentRefusalText(true)==nullptr,"an observation of the controlled character queues Auto walk");
        // Backslash during a scene read the route and then refused. Refuse first, truthfully.
        using ffx::nav::routeStartRefusal;
        const auto during=[](const wchar_t* text) {return text && std::wstring(text)==L"Auto walk unavailable during a scene.";};
        check(during(routeStartRefusal(true,false,true,true,false,false)),"a route request during a scene refuses before any route, saying a scene is playing");
        // Djose: an open message box was called a scene, and 20 seconds after the Destruction Sphere
        // insert, with field control still held by the game's script, "during a scene" was said with
        // no scene visible. Name what actually holds the field.
        const auto is=[](const wchar_t* text,const wchar_t* expected) {return text && std::wstring(text)==expected;};
        check(is(routeStartRefusal(true,true,false,false,true,true),L"Auto walk unavailable while a message is open.") && is(routeStartRefusal(true,false,false,true,true,true),L"Auto walk unavailable while a message is open."),"a route request with a message box open names the message");
        const wchar_t* controlling=L"Auto walk unavailable: the game is controlling the player. Try again when you can move.";
        check(is(routeStartRefusal(true,true,false,false,false,false),controlling),"field control held by the game without a scene or message says so");
        // A script hold leaves message mode set with no text window. Do not tell the player to
        // close a message that is not on screen; message mode alone still refuses the walk.
        check(is(routeStartRefusal(true,true,false,true,true,false),controlling) && is(routeStartRefusal(true,true,true,true,true,false),controlling),"message mode without visible text says the game holds the player");
        check(routeStartRefusal(true,true,true,false,false,false)==ffx::nav::intentRefusalText(false),"a field without the controlled character refuses before any route");
        check(!routeStartRefusal(true,true,true,true,false,false) && !routeStartRefusal(false,false,false,false,true,true),"an open field, or Auto walk off, reads the route as before");
        // Djose: Backslash on "Pedestal reset tile, currently inactive" said only "12 west" and never walked.
        check(ffx::nav::inactiveRouteText(L"Pedestal reset tile",L"12 west")==L"Auto walk unavailable: Pedestal reset tile is currently inactive. Route: 12 west","an inactive destination refuses Auto walk by name and still reads the route");
        check(ffx::nav::inactiveRouteText(L"Pedestal",L"")==L"Auto walk unavailable: Pedestal is currently inactive.","an inactive destination inside its zone refuses without an empty route");
        // Turning Hide unreachable on starts a check; until verdicts arrive the visible count is the
        // unfiltered one, so "6 of 35" would later become "6 of 10". Speak the row without "N of M".
        check(!ffx::nav::rowCountSettled(true,true),"turning Hide unreachable on omits N of M while reachability is checked");
        check(ffx::nav::rowCountSettled(true,false) && ffx::nav::rowCountSettled(false,true) && ffx::nav::rowCountSettled(false,false),"a settled or unfiltered list keeps N of M");
        // Entering Macalania - Trials, ] said "2 of 11", "5 of 23", "4 of 13" while the room loaded.
        // A total is spoken after complete observations agree on the native rows in this room.
        // Djose: while a pushed pedestal dropped and while the central lift rode, verdicts computed
        // mid-animation hid the selected row and the mod said "Pedestal is unreachable" and the next
        // row, unprompted. A loss is spoken only while the player holds the field; otherwise the
        // selection is kept and the next command after control returns reports it.
        check(!ffx::nav::selectionLossSpoken(true,false),"a selection hidden while the game holds player control stays silent");
        check(!ffx::nav::selectionLossSpoken(false,true),"a selection hidden during a scene or window stays silent");
        check(ffx::nav::selectionLossSpoken(true,true),"a selection hidden while the player has the field is still spoken");
        // Repeated copies of one worker collapse. Another worker that reports
        // the same name and position can still be a separate interaction.
        {
            const auto sphere=[](int worker,double x,bool inactive) {ffx::Entity e;e.name=L"Sphere";e.category=L"Objects";e.worker=worker;e.position={x,0,0};e.inactive=inactive;return e;};
            std::vector<ffx::Entity> spheres{sphere(1,0,true),sphere(1,.2,true),sphere(2,0,true),sphere(1,0,false),sphere(-1,0,true),sphere(-1,0,true)};
            ffx::nav::collapseInactiveDuplicates(spheres);
            check(spheres.size()==5 && spheres[0].worker==1 && spheres[1].worker==2 && !spheres[2].inactive &&
                spheres[3].worker<0 && spheres[4].worker<0,"only repeated inactive rows with the same native identity collapse");
        }
        // Djose: a Take / Do nothing choice froze the player and the reachable list shrank from 19 to
        // 8 until the prompt closed. While a message, scene or scripted freeze holds the field, a
        // rescan keeps the last verdicts instead of starting a new check.
        check(!ffx::nav::reachabilityRefreshAllowed(true,false,true) && !ffx::nav::reachabilityRefreshAllowed(true,true,true),"a choice prompt keeps the last reachable list");
        check(!ffx::nav::reachabilityRefreshAllowed(false,true,false) && !ffx::nav::reachabilityRefreshAllowed(true,false,false),"a scene or a scripted freeze keeps the last reachable list");
        check(ffx::nav::reachabilityRefreshAllowed(true,true,false),"an open field with player control rechecks reachability");
        // Djose Pedestal: "5 southwest, 1 south, bear right, 1 south, 1 southwest, bear right, ..."
        // read fourteen parts before Auto walk started. Speak the first three legs and count the rest.
        {
            using ffx::nav::capRouteText;
            const std::wstring pedestal=L"5 southwest, 1 south, bear right, 1 south, 1 southwest, bear right, 1 southwest, 1 west, bear right, 1 west, 1 northwest, bear right, 1 northwest, 1 north";
            check(capRouteText(pedestal)==L"5 southwest, 1 south, bear right, 1 south, then 7 more turns","a long Auto walk route speaks three legs and counts the remaining turns");
            check(capRouteText(L"2 southeast, 3 east, 1 north, 4 west")==L"2 southeast, 3 east, 1 north, then 1 more turn","one remaining turn is counted in the singular");
            check(capRouteText(L"19 north, 2 northeast, 4 east")==L"19 north, 2 northeast, 4 east" && capRouteText(L"")==L"","a route of three legs or fewer is read in full");
        }
        ffx::nav::ListStability list;
        list.observe(7,false);check(!list.totals(false,false),"the first scan in a new room omits N of M");
        check(list.requestConfirmation() && !list.requestConfirmation(),"one follow-up request suffices while waiting for native events");
        list.observe(7,false);check(!list.totals(false,false),"different rows with the same count do not confirm the list");
        list.observe(7,true);check(list.totals(false,false),"the next matching observation confirms the list");
        list.observe(7,false);check(list.totals(false,false),"a native insertion or removal keeps the confirmed list available");
        list.observe(8,true);check(!list.totals(false,false) && list.requestConfirmation(),"a new room needs its own observations");
        {
            ffx::nav::ListStability hall;
            hall.observe(9,false);hall.observe(9,true);
            check(hall.totals(false,true),"a confirmed unfiltered list has totals during checks");
            check(!hall.totals(true,true),"filtered totals wait for the current results");
            check(hall.totals(true,false),"the filtered total returns once checks complete");
        }
    }
    {
        // Besaid (F18): with Hide unreachable on, the trial's recesses, glyphs, chest and pedestal
        // were hidden although Auto walk reached them. Interaction rows stay listed and say
        // "may be unreachable"; only other rows (exits, people) are hidden.
        using ffx::nav::hiddenAsUnreachable;using ffx::nav::reachabilityNote;
        ffx::Entity recess;recess.name=L"Glyph Sphere recess";recess.category=L"Object";recess.authoredTrialControl=true;recess.unreachable=true;
        ffx::Entity chest;chest.category=L"Treasure Chest";chest.unreachable=true;
        ffx::Entity save;save.category=L"Save Sphere";save.unreachable=true;
        ffx::Entity pedestal;pedestal.name=L"Pedestal";pedestal.category=L"Object";pedestal.pushControl=1;pedestal.unreachable=true;
        ffx::Entity exit;exit.category=L"Exit";exit.unreachable=true;
        ffx::Entity npc;npc.category=L"NPC";npc.unreachable=true;
        check(!hiddenAsUnreachable(recess,true) && !hiddenAsUnreachable(chest,true) && !hiddenAsUnreachable(save,true) && !hiddenAsUnreachable(pedestal,true),
            "recesses, glyphs, chests, save spheres and pedestals are never hidden as unreachable");
        check(hiddenAsUnreachable(exit,true) && hiddenAsUnreachable(npc,true),"other unreachable rows are still hidden");
        check(!hiddenAsUnreachable(exit,false) && !hiddenAsUnreachable(npc,false),"Hide unreachable off hides nothing");
        auto reachable=recess;reachable.unreachable=false;
        check(std::wstring(reachabilityNote(recess,true))==L", may be unreachable" && !*reachabilityNote(recess,false) && !*reachabilityNote(reachable,true),
            "a listed row checked unreachable says so only while Hide unreachable is on");
    }
    {
        // The guide's current target is never hidden, whatever kind of row it is: the guide
        // tells the player to go there, so the list must offer it.
        using ffx::nav::hiddenAsUnreachable;using ffx::nav::guideStepRow;
        ffx::Entity exit;exit.category=L"Exit";exit.unreachable=true;
        check(!hiddenAsUnreachable(exit,true,true) && hiddenAsUnreachable(exit,true,false),"the guide's current target stays listed while other unreachable rows hide");
        // Rows match the step like the guide's own target lookup: same script part and worker,
        // and a push row only for a push step (a pedestal worker also lists its sphere recess).
        check(guideStepRow(3,39,false,3,39,false),"the step's worker in the guide's part is its target");
        check(!guideStepRow(2,39,false,3,39,false) && !guideStepRow(3,40,false,3,39,false),"another part or worker is not the target");
        check(!guideStepRow(3,7,true,3,7,false) && guideStepRow(3,7,true,3,7,true),"a push row matches only a push step");
    }
    {
        using ffx::nav::hiddenAsUnreachable;
        ffx::Entity seal;seal.name=L"Seal";seal.category=L"Event";seal.inactive=true;seal.unreachable=true;
        ffx::Entity exit;exit.name=L"Exit";exit.category=L"Exit";exit.inactive=true;exit.unreachable=true;
        ffx::Entity trigger;trigger.name=L"Event";trigger.category=L"Event";
        ffx::Entity story=trigger;story.name=L"Tidus talks to Wakka";
        ffx::Entity recess;recess.name=L"Hidden sphere recess";recess.category=L"Object";recess.authoredTrialControl=true;
        check(hiddenAsUnreachable(seal,true) && hiddenAsUnreachable(exit,true),
            "ordinary unreachable destinations can be filtered whether active or inactive");
        check(!hiddenAsUnreachable(trigger,true) && !hiddenAsUnreachable(story,true) && !hiddenAsUnreachable(recess,true),
            "valid events and recesses remain listed regardless of their name or actor");
        trigger.unreachable=true;
        check(!hiddenAsUnreachable(trigger,true,true) && hiddenAsUnreachable(trigger,true),
            "an unreachable generic event remains listed when it is the current guide target");
        recess.progressionBlocked=true;
        check(hiddenAsUnreachable(recess,true,true) && !hiddenAsUnreachable(recess,false,true),
            "only the optional filter enforces a proved gate, even for the current guide target");
        recess.progressionBlocked=false;
        check(!hiddenAsUnreachable(recess,true),"opening the gate permits the same recess to return immediately");
    }
    {
        // Room state is the trial's script values (sphere inserted, wall destroyed). Verdicts from
        // before a change are not carried onto the new scan; rows show until checked again.
        struct Row {unsigned binding=0;int value=0;unsigned high=1,element=0;};
        struct Bindings {std::array<Row,4> rows{};unsigned count=0;};
        struct Part {Bindings bindings;bool bindingsReady=false;};
        std::array<Part,2> parts{};parts[0].bindingsReady=true;parts[0].bindings.count=2;
        parts[0].bindings.rows[0]={0x5c0000ac,0};parts[0].bindings.rows[1]={0x5c0000cc,0};
        const auto before=ffx::nav::roomStateToken(parts,2);
        check(ffx::nav::roomStateToken(parts,2)==before,"the same trial values give the same room state");
        parts[1].bindings.count=1;parts[1].bindings.rows[0]={1,5};
        check(ffx::nav::roomStateToken(parts,2)==before,"parts without ready values do not change the room state");
        parts[0].bindings.rows[1].value=1;
        check(ffx::nav::roomStateToken(parts,2)!=before,"a changed trial value changes the room state");
        std::vector<ffx::Entity> earlier{row(1,1),row(2,2)};earlier[0].unreachable=true;
        auto same=std::vector<ffx::Entity>{row(1,1),row(2,2)};ffx::nav::keepVerdicts(same,earlier,[](const ffx::Entity& e) {return e.actor;});
        auto changed=std::vector<ffx::Entity>{row(1,1),row(2,2)};ffx::nav::keepVerdicts(changed,earlier,[](const ffx::Entity& e) {return e.actor;},false);
        check(same[0].unreachable && !changed[0].unreachable,"a room state change drops carried verdicts until the next check");
        earlier[0].inactive=true;earlier[1].progressionBlocked=true;earlier[1].unreachable=true;
        ffx::nav::keepVerdicts(changed,earlier,[](const ffx::Entity& e) {return e.actor;});
        check(!changed[0].unreachable && !changed[1].unreachable,"native activation or an opening gate rejects an old verdict for the same row");
    }
    // Battle resume: the fresh scan finds the walked destination again by its facts.
    {
        const auto named=[](unsigned id,const wchar_t* name,double x,unsigned push=0) {ffx::Entity e;e.id=id;e.name=name;e.position={x,0,0};e.pushControl=push;return e;};
        std::vector<ffx::Entity> rows{named(7,L"Save Sphere",100),named(9,L"Chest",10),named(9,L"Chest",30),named(9,L"Chest",200)};
        rows[0].worker=4;rows[1].worker=5;rows[2].worker=6;rows[3].worker=7;
        const auto label=[](const ffx::Entity& e){return e.name;};
        ffx::nav::ResumeRequest target;
        target.id=9;target.worker=6;target.position={10,0,0};
        wcscpy_s(target.name.data(),target.name.size(),L"Chest");
        check(ffx::nav::resumeRow(rows,target,label)==2,"resume keeps the original destination even next to another chest");
        target.position={120,0,0};
        check(ffx::nav::resumeRow(rows,target,label)==-1,"a destination far from its old position is not resumed");
        target.position={30,0,0};target.pushControl=3;
        check(ffx::nav::resumeRow(rows,target,label)==-1,"a push target matches only the same push control");
        target.pushControl=0;rows.push_back(rows[2]);
        check(ffx::nav::resumeRow(rows,target,label)==-1,"ambiguous native identity does not resume a walk");
    }
    std::puts("PASS: synthetic navigation order, insertion/removal, explicit refresh, unreachable selection skip and normalized camera-cut threshold.");
}
