#include "nav_browser.hpp"
#include "nav_categories.hpp"
#include "camera_direction.hpp"
#include "settings.hpp"

namespace ffx::nav {
bool Browser::inCategory(const Entity& e) const {
    return !category || e.category==categoryName(category);
}

bool Browser::visible(const Entity& e,bool hideUnreachable,bool guideTarget) const {
    return !hiddenAsUnreachable(e,hideUnreachable,guideTarget) &&
        inCategory(e);
}

BrowserRows Browser::rows(const Visible& visibleRow) const {
    BrowserRows result;
    for(const auto& e:entities) if(visibleRow(e)) result.push_back(&e);
    return result;
}

bool Browser::reidentify(const BrowserRows& rows,const std::function<bool(const Entity&)>& matches) {
    const auto found=std::find_if(rows.begin(),rows.end(),[&](const Entity* e){return matches(*e);});
    selected=found==rows.end()?0:static_cast<unsigned>(found-rows.begin());
    return found!=rows.end();
}

bool Browser::browse(BrowseAction action,const Visible& visibleRow,const Visible& matches,const Heading& heading,
                     const Row& announce,const Route& route) {
    const bool cycle=action==BrowseAction::CategoryNext || action==BrowseAction::CategoryPrevious;
    const bool scan=action==BrowseAction::List;
    if(cycle) category=nextCategory(category,action==BrowseAction::CategoryNext?1:-1);
    const auto filtered=rows(visibleRow);
    const unsigned count=static_cast<unsigned>(filtered.size());
    const bool hasCurrent=cycle || scan || !matches || reidentify(filtered,matches);
    if(cycle || scan) {
        selected=0;
        heading(cycle?categoryHeading(category,count):scanHeading(category,count));
    }
    if(action==BrowseAction::Route) {
        route(hasCurrent && selected<count?filtered[selected]:nullptr,count);
        return hasCurrent && selected<count;
    }
    if(!count) return false;
    if(action==BrowseAction::Next || action==BrowseAction::Previous) {
        step=action==BrowseAction::Next?1:-1;
        if(hasCurrent || step<0) selected=nextRow(selected,count,step);
    }
    if(selected>=count) selected=0;
    announce(*filtered[selected],count,!cycle && !scan,action!=BrowseAction::Distance);
    return true;
}

bool DeferredBrowser::select(BrowseAction action,std::vector<Entity> found,const Heading& heading) {
    const auto key=[](const Entity& e){return std::make_pair(e.worker,e.id);};
    refresh([&]{return std::move(found);},key,row.worker>=0 && action!=BrowseAction::List);
    const bool chosen=browse(action,[&](const Entity& e){return inCategory(e);},
        [&](const Entity& e){return key(e)==key(row);},heading,
        [&](const Entity& e,unsigned total,bool cut,bool index) {
            row=e;count=total;interrupt=cut;indexed=index;
        },[](const Entity*,unsigned){});
    if(!chosen) row={};
    return chosen;
}

std::wstring DeferredBrowser::describe(std::wstring name,Point position,const std::wstring& place) {
    if(name.empty()) return {};
    row.name=std::move(name);row.position=position;
    auto text=row.name+(indexed?L", ":L": ")+place;
    if(row.inactive) text+=L", currently inactive";
    if(indexed) text+=menuIndex(selected,count);
    return text;
}

// Clock positions after a distance take "at"; here and unknown stand alone.
std::wstring destinationDirection(Point from,Point to,bool height,const wchar_t* clockPrefix) {
    const Point delta{to.x-from.x,height?to.y-from.y:0,to.z-from.z};
    if(!setting(Setting::ClockDirections)) return direction({delta.x,0,delta.z});
    Point forward,right;const bool valid=cameraBasis(forward,right);
    auto text=destinationClockText(delta,forward,valid,1,false);
    return text.rfind(L"here",0)==0 || text==L"unknown"?text:clockPrefix+text;
}

std::wstring Browser::rowLine(const Entity& e,Point player,unsigned count,bool indexed,const std::function<bool()>& totals,
                              const std::wstring& swim,const std::wstring& side,double unitsPerStep) const {
    std::wstring text=label(e);
    if(e.swimDepth) text+=L". "+swim;
    else {
        wchar_t distance[40]{};
        swprintf_s(distance,L"%.1f",distanceXZ(player,e.position)/unitsPerStep);
        text+=(indexed?L", ":L": ")+std::wstring(distance)+L" steps "+destinationDirection(player,e.position);
    }
    if(e.inactive) text+=L", currently inactive";
    text+=reachabilityNote(e,setting(Setting::HideUnreachable)!=0);
    if(!side.empty()) text+=L". "+side;
    if(indexed && totals()) text+=menuIndex(selected,count);
    return text;
}
}
