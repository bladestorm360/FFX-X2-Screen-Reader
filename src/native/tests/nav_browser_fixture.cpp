#include "../nav_browser.hpp"
#include "../settings.hpp"
#include "../nav_categories.hpp"
#include <cstdio>
#include <cstdlib>

namespace ffx {
int setting(Setting) {return 0;}
std::wstring menuIndex(unsigned i,unsigned n) {return L", "+std::to_wstring(i+1)+L" of "+std::to_wstring(n);}
std::wstring direction(Point) {return L"north";}
bool cameraBasis(Point&,Point&) {return false;}
double distanceXZ(Point a,Point b) {return std::hypot(a.x-b.x,a.z-b.z);}
}

int main() {
    using namespace ffx;
    using namespace ffx::nav;
    Browser b;
    Entity a,c;
    a.worker=1; a.name=L"Door"; a.category=L"Exit"; a.position.x=11.13;
    c.worker=2; c.name=L"Guard"; c.category=L"NPC";
    b.entities={a,c};
    auto visible=[&](const Entity& e){return b.visible(e,false,false);};
    std::vector<std::wstring> lines;
    auto run=[&](BrowseAction action) {
        lines.clear();
        return b.browse(action,visible,{},[&](std::wstring s){lines.push_back(std::move(s));},
            [&](const Entity& e,unsigned n,bool interrupt,bool indexed){
                if(interrupt!=(action==BrowseAction::Previous || action==BrowseAction::Next)) std::exit(1);
                lines.push_back(b.rowLine(e,{},n,indexed,[]{return true;},L"",L""));
            },[](const Entity*,unsigned){std::exit(1);});
    };
    unsigned checks=0;
    auto check=[&](bool ok,const char* what){++checks;if(!ok){std::printf("FAIL: %s\n",what);std::exit(1);}};
    check(std::wstring(catalogCategoryName(0)).empty() && std::wstring(catalogCategoryName(5))==L"NPC" &&
        std::wstring(catalogCategoryName(6))==L"Object" && std::wstring(catalogCategoryName(7))==L"Shop",
        "catalog IDs keep their original order");
    run(BrowseAction::List);
    check(lines==std::vector<std::wstring>{L"2 All",L"Door, 1.0 steps north, 1 of 2"},"scan heading and row");
    run(BrowseAction::Previous);
    check(b.selected==1 && lines.back()==L"Guard, 0.0 steps north, 2 of 2","previous wraps to final row");
    run(BrowseAction::Next);
    check(b.selected==0,"next wraps to first row");
    run(BrowseAction::CategoryPrevious);
    check(lines==std::vector<std::wstring>{L"category: Object, 0"},"backward category wraps");
    run(BrowseAction::CategoryNext); run(BrowseAction::CategoryNext);
    check(lines==std::vector<std::wstring>{L"category: Exit, 1",L"Door, 1.0 steps north, 1 of 1"},"filtered heading and first row");
    run(BrowseAction::List);
    check(lines.front()==L"1 Exits","filtered scan plural");
    run(BrowseAction::CategoryPrevious);
    b.refresh([&]{return std::vector<Entity>{c,a};},[](const Entity& e){return e.worker;},false);
    check(b.reidentify(b.rows(visible),[&](const Entity& e){return e.worker==a.worker;}) && b.selected==1,"re-identify moved row");
    check(!b.reidentify(b.rows(visible),[](const Entity& e){return e.worker==99;}) && b.selected==0,"lost identity resets index");
    b.selected=5; run(BrowseAction::Next);
    check(b.selected==0,"next steps a stale index before wrapping, as FFX did");
    b.selected=5; run(BrowseAction::Previous);
    check(b.selected==0,"previous steps a stale index before wrapping, as FFX did");
    std::printf("Destination browser: %u checks passed\n",checks);
}
