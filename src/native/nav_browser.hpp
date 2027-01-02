#pragma once
#include "navigation_order.hpp"
#include <functional>
#include <optional>

namespace ffx::nav {
enum class BrowseAction { List, Next, Previous, CategoryNext, CategoryPrevious, Distance, Route, Position, Filter };

inline constexpr double UnitsPerStep=11.13;
inline constexpr wchar_t NoDestinations[]=L"Field destinations unavailable.";
inline constexpr wchar_t NavigationBusy[]=L"Navigation is busy. Try again.";
inline constexpr wchar_t NoEntitySelected[]=L"No entity selected";

using BrowserRows = std::vector<const Entity*>;
struct Browser {
    std::vector<Entity> entities;
    unsigned category=0, selected=0;
    int step=1;

    bool inCategory(const Entity&) const;
    bool visible(const Entity&,bool hideUnreachable,bool guideTarget) const;
    using Visible = std::function<bool(const Entity&)>;
    BrowserRows rows(const Visible&) const;
    bool reidentify(const BrowserRows&,const std::function<bool(const Entity&)>& matches);

    // Capture and identity come from owned game data. Keep stable order while browsing.
    template<class Capture,class Key>
    bool refresh(Capture capture,Key key,bool held) {
        std::optional<std::vector<Entity>> found=capture();
        if(!found) return false;
        orderEntities(*found,entities,key,held);
        entities=std::move(*found);
        return true;
    }

    using Heading = std::function<void(std::wstring)>;
    using Row = std::function<void(const Entity&,unsigned count,bool interrupt,bool indexed)>;
    using Route = std::function<void(const Entity*,unsigned count)>;
    bool browse(BrowseAction,const Visible&,const Visible& matches,const Heading&,const Row&,const Route&);
    std::wstring rowLine(const Entity&,Point player,unsigned count,bool indexed,const std::function<bool()>& totals,
        const std::wstring& swim,const std::wstring& side,double unitsPerStep=UnitsPerStep) const;
};

// A label can arrive after the selection. Keep ordering, selection, category
// and row speech in the browser while a reader resolves the selected identity.
struct DeferredBrowser : Browser {
    Entity row;
    unsigned count=0;
    bool indexed=false,interrupt=false;
    bool select(BrowseAction,std::vector<Entity>,const Heading&);
    // The caller owns the distance and direction words, such as a grid offset.
    std::wstring describe(std::wstring name,Point position,const std::wstring& place);
};

std::wstring destinationDirection(Point from,Point to,bool height=true,const wchar_t* clockPrefix=L"at ");
inline const std::wstring& label(const Entity& e) {return e.name.empty()?e.category:e.name;}
}
