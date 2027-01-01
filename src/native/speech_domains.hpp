#pragma once
#include "speech_capture.hpp"
#include <cstring>
#include <type_traits>
namespace ffx::speechq {
constexpr unsigned DomainBase=256,DomainLimit=32;
enum Domain : unsigned {DialogueVoiceDomain=0,MovieVoiceDomain=1,NamingDomain=2,SelectionDetailDomain=3,SystemMenuDomain=4,EscMenuDomain=5,TextPlanDomain=6,BattleStatusDomain=7,MinigameDomain=8,ButterflyDomain=9,Ffx2MenuDomain=10,Ffx2TitleDomain=11,Ffx2ConfigDomain=13,Ffx2ShopDomain=14,Ffx2ItemsDomain=15,Ffx2AbilitiesDomain=16,Ffx2GridDomain=17,Ffx2PartyDomain=18,Ffx2DialogueDomain=19,Ffx2BattleDomain=20,Ffx2BattleEventsDomain=21,Ffx2BattlePartyDomain=22,Ffx2BattleResultsDomain=23,Ffx2NavigationDomain=24,Ffx2LocationDomain=25,Ffx2LiftDomain=26,Ffx2WalkDomain=27,Ffx2CelsiusMapDomain=28,Ffx2MissionDomain=29,Ffx2LmDomain=30,Ffx2LmBrowserDomain=31};
enum ContextFlags : unsigned {SpeechEnabled=1,QueueProtected=2,ModalOpen=4,TutorialOpen=8};
inline bool modProducer(const char* producer) {return producer && std::strncmp(producer,"mod-",4)==0;}
using DomainHandler=void(*)(const Header&,const std::wstring&);
using DomainReset=void(*)(unsigned);
using DomainMaintenance=void(*)();
using DomainProtection=bool(*)(const Header&);
void registerDomainProtection(unsigned,DomainProtection,DomainMaintenance reset);
bool domainsProtectSpeech(const Header&); // Lock-free copied phase state only; Native and preparation.
void resetDomainProtection(); // Native Stop/reset/explicit protection release, atomic invalidation only.
void registerDomain(unsigned,DomainHandler,DomainReset);
void dispatchDomain(const Header&,const std::wstring&);
void resetDomains(unsigned);
// Preparation owner only: a late marker cannot clear fresh same-epoch audio.
void advanceDomains(unsigned);
void registerDomainMaintenance(unsigned,DomainMaintenance);
void maintainDomains(); // Preparation owner only, after draining captures.
void notifyPreparation() noexcept; // Copied-data dependency became ready; no native work/SDK call.
bool captureDomain(unsigned,const void* data,unsigned bytes,const wchar_t* text,unsigned length,unsigned epoch);
// Preparation-owner-only: emit already-owned output at its logical event point,
// preserving the originating native event's cancellation/modal/protection state.
bool emitOwned(std::wstring,const Header&,const char* producer,bool voiced=false,bool interrupt=false);
// As above, but F11 repeats repeatText instead of the spoken text.
bool emitOwned(std::wstring,const Header&,const char* producer,bool voiced,bool interrupt,const std::wstring& repeatText);
template<class T> bool captureDomain(unsigned domain,const T& data,unsigned epoch,const std::wstring& text={}) {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T)%sizeof(wchar_t)==0);
    return captureDomain(domain,&data,sizeof(T),text.data(),static_cast<unsigned>(text.size()),epoch);
}
// Preparation owner only: copy a trivially copyable domain packet back out.
template<class T> bool ownedSnapshot(const Header& header,const std::wstring& owned,T& out) {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T)%sizeof(wchar_t)==0);
    if(header.generation!=generation() || owned.size()!=sizeof(T)/sizeof(wchar_t)) return false;
    std::memcpy(&out,owned.data(),sizeof(T));
    return true;
}
}
