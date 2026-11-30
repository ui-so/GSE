#pragma once
#include "Village.h"
#include <array>
#include <string>
namespace Journey
{
enum class Stage
{
    MeetBroker,
    HuntRoad,
    ClaimHunt,
    RecordLake,
    NextVillage,
    MeetJeweler,
    FindNextWork,
    HuntPort,
    ClaimGift,
    RecordHarbor,
    VisitForest,
    MeetChild,
    RecordFlowers,
    CheckWarning,
    FindFamily,
    EscortFamily,
    VisitCleric,
    RecordStillness,
    CompareRecords,
    VisitArchive,
    MeetScholar,
    TraceTrade,
    LearnOrigin,
    RecordArchive,
    NextMine,
    MeetMiner,
    RepairSword,
    RecordMine,
    EnterCavern,
    FindCore,
    DestroyClusters,
    AttackCore,
    ContinueAttack,
    CoreDestroyed,
    Ending,
    Complete
};
enum class Site
{
    Lake,
    Harbor,
    Flowers,
    Stillness,
    Archive,
    Mine
};
struct Reward
{
    int coins = 0, experience = 0;
};
class Quest
{
  public:
    static constexpr int ChapterSteps = int(Stage::Complete), PageTotal = 6;
    Stage Current() const
    {
        return stage_;
    }
    int Step() const
    {
        return int(stage_);
    }
    bool Complete() const
    {
        return stage_ == Stage::Complete;
    }
    bool HasObjective() const
    {
        return stage_ < Stage::CoreDestroyed;
    }
    bool Hunting() const
    {
        return stage_ == Stage::HuntRoad || stage_ == Stage::HuntPort;
    }
    bool Unlocked(int page) const;
    int PageCount() const;
    int ContractsCompleted() const
    {
        return contracts_;
    }
    int ContractKills() const
    {
        return huntKills_;
    }
    int RewardCoins() const
    {
        return rewardCoins_;
    }
    bool CarryingSupplies() const
    {
        return false;
    }
    bool RepeatableActive() const
    {
        return false;
    }
    bool PeopleUnlocked() const
    {
        return stage_ >= Stage::RecordStillness;
    }
    bool Cavern() const
    {
        return stage_ >= Stage::FindCore;
    }
    bool Terminal() const
    {
        return stage_ >= Stage::CoreDestroyed;
    }
    float EndingTime() const
    {
        return endingTime_;
    }
    float Fade() const;
    int CoreHealth() const
    {
        return coreHealth_;
    }
    int CrystalHealth(int index) const;
    Scene::Position CrystalPosition(int index) const;
    bool Strike(Scene::Position player, Scene::Position facing, bool magic = false);
    const char *StageKey() const;
    std::wstring Objective() const;
    const wchar_t *Hint() const;
    int TargetNpc() const;
    Scene::Position TargetPoint() const;
    Village::Phase RequiredPhase() const;
    std::wstring Dialogue(int npc, Village::Phase phase) const;
    void Talk(int npc, bool frozen, Village::Phase phase, int totalKills = 0);
    int Record(Site site, Village::Phase phase);
    void Update(float dt, Scene::Position player, Village::Phase phase, int totalKills = 0,
                bool familyResolved = false);
    Reward TakeReward();
    static const wchar_t *PageTitle(int page);
    const wchar_t *PageNote(int page) const;
    static bool RunTests(std::string &report);

  private:
    Stage stage_ = Stage::MeetBroker;
    std::array<bool, PageTotal> pages_{};
    std::array<int, 3> clusters_{{24, 24, 24}};
    int coreHealth_ = 96, killBaseline_ = 0, huntKills_ = 0, contracts_ = 0, rewardCoins_ = 0;
    float strikeCooldown_ = 0, endingTime_ = 0;
    Reward pending_{};
    void Advance();
    void Award(int coins, int experience);
};
} // namespace Journey
