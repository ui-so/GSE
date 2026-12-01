#include "Journey.h"
#include "Profiler.h"
#include <algorithm>
#include <cmath>
namespace Journey
{
namespace
{
constexpr int Inn = 0, Fisher = 3, Jeweler = 25, Sailor = 38, Child = 58, Herbalist = 57;
constexpr int ForestCleric = 56, Guard = 44, Scholar = 60, Trader = 65, Miner = 80, Smith = 88;
float Distance(Scene::Position a, Scene::Position b)
{
    return std::hypot(a.x - b.x, a.y - b.y);
}
} // namespace
bool Quest::Unlocked(int page) const
{
    return page >= 0 && page < PageTotal && pages_[size_t(page)];
}
int Quest::PageCount() const
{
    return int(std::count(pages_.begin(), pages_.end(), true));
}
void Quest::Advance()
{
    if (!Complete())
    {
        stage_ = Stage(Step() + 1);
        Profiler::Event("journey_stage_changed", StageKey());
    }
}
void Quest::Award(int coins, int experience)
{
    pending_.coins += coins;
    pending_.experience += experience;
    rewardCoins_ += coins;
    ++contracts_;
    Profiler::Event("contract_reward_claimed", std::to_string(contracts_));
}
Reward Quest::TakeReward()
{
    auto r = pending_;
    pending_ = {};
    return r;
}
const char *Quest::StageKey() const
{
    static const char *keys[] = {"rubel_inn",
                                 "village_bread_delivery",
                                 "inspect_lake_dock",
                                 "rubel_hunt",
                                 "rubel_pay",
                                 "fisher_lakeside_life",
                                 "rubel_sketch",
                                 "prepare_westbound_contract",
                                 "travel_seiren",
                                 "jewelry_trend",
                                 "inspect_harbor_cargo",
                                 "hear_harbor_life",
                                 "teo_gift_job",
                                 "seiren_hunt",
                                 "gift_delivered",
                                 "harbor_sketch",
                                 "harbor_departure_report",
                                 "travel_silver",
                                 "miel_meeting",
                                 "herbalist_local_job",
                                 "inspect_forest_herbs",
                                 "unfinished_picture",
                                 "familiar_warning",
                                 "rescue_miel",
                                 "escort_miel",
                                 "care_for_survivor",
                                 "remember_erna",
                                 "stone_reaction",
                                 "forest_departure_memory",
                                 "travel_arden",
                                 "crystal_history",
                                 "archive_witness_records",
                                 "trade_route",
                                 "inspect_caravan_ledger",
                                 "summon_origin",
                                 "archive_sketch",
                                 "caravan_route_report",
                                 "travel_bergen",
                                 "miner_discovery",
                                 "inspect_mine_supply",
                                 "mine_workers_testimony",
                                 "sword_repair",
                                 "mine_sketch",
                                 "mine_lamp_delivery",
                                 "enter_cavern",
                                 "find_core",
                                 "break_clusters",
                                 "strike_core",
                                 "hwi_fading",
                                 "core_destroyed",
                                 "last_companion",
                                 "complete"};
    static_assert(sizeof(keys) / sizeof(keys[0]) == ChapterSteps + 1);
    return keys[Step()];
}
std::wstring Quest::Objective() const
{
    static const wchar_t *steps[] = {L"리운드 · 마렌에게 오늘의 일거리 묻기",
                                     L"리운드 · 제빵사 오렌의 여행용 식량 확인",
                                     L"리운드 · 선착장 물자 곁에서 E로 인계 확인",
                                     L"숲길 마물 두 마리 토벌",
                                     L"마렌에게 보수 받기",
                                     L"리운드 · 오르벤에게 호숫가의 일상과 선물 이야기 듣기",
                                     L"호수 옆에서 P로 휘와 화의 하루 기록",
                                     L"리운드 · 로제에게 물자 운송 보수를 받고 서쪽 길 준비",
                                     L"청파도 광장으로 이동",
                                     L"장신구 제작자 리네와 대화",
                                     L"청파도 · 부두 창고 앞에서 E로 화물 표식 확인",
                                     L"청파도 · 바다 사제 루메에게 항구의 생활 듣기",
                                     L"테오에게 아버지의 선물 이야기 듣기",
                                     L"항구로 이어지는 길의 마물 두 마리 토벌",
                                     L"테오에게 보고하고 선물 전달 돕기",
                                     L"청파도 기록 지점에서 P로 항구 그리기",
                                     L"청파도 · 카이에게 화물 조사 보고 후 북쪽 길 안내받기",
                                     L"녹엽 광장으로 이동",
                                     L"미엘과 에르나 만나기",
                                     L"녹엽 · 에르나에게 물레방아 약초 운송 일감 받기",
                                     L"녹엽 · 물레방아 곁에서 E로 약초 상자 확인",
                                     L"미엘 곁에서 P로 큰 나무 아래 그림 시작",
                                     L"파수꾼에게 탈색 징후 확인",
                                     L"미엘에게 E로 대피 안내",
                                     L"미엘이 녹엽 집결지에 도착할 때까지 동행",
                                     L"집결지의 돌봄 담당자와 대화",
                                     L"멈춘 숲 경계에서 P로 에르나의 이야기 기록",
                                     L"미엘과 돌에 반응하는 화 살피기",
                                     L"녹엽 · 하엘과 남은 사람들의 생활을 확인하고 떠날 준비",
                                     L"아르덴 광장으로 이동",
                                     L"엘리안에게 오래된 수정 문헌 듣기",
                                     L"아르덴 · 사서 아델라에게 수정 거래 기록 듣기",
                                     L"바르크에게 작은 돌의 유통 경로 확인",
                                     L"아르덴 · 상인 조합 앞에서 E로 운송 장부 대조",
                                     L"엘리안과 문헌을 대조해 화의 기원 알아내기",
                                     L"아르덴 기록 지점에서 P로 단서 정리",
                                     L"아르덴 · 자히르에게 운송 경로를 보고하고 다음 산길 준비",
                                     L"베르겐 광장으로 이동",
                                     L"광부 로한에게 최초 발견 장소 묻기",
                                     L"베르겐 · 광석 야적장 곁에서 E로 작업 물자 확인",
                                     L"베르겐 · 성소의 리다에게 광부들의 일상 듣기",
                                     L"노아에게 검 정비받기",
                                     L"베르겐 기록 지점에서 P로 돌아올 풍경 그리기",
                                     L"베르겐 · 보급상 마르타에게 등불을 받아 광산행 준비",
                                     L"베르겐 외곽 광산 입구로 이동",
                                     L"화가 이끄는 수정 공동으로 진입",
                                     L"Space 검으로 수정 군집 세 개 파괴",
                                     L"거대한 수정 본체에 검 공격",
                                     L"탈색되는 손을 보고도 검 공격 계속",
                                     L"부서지는 수정",
                                     L"마지막 동행",
                                     L""};
    static_assert(sizeof(steps) / sizeof(steps[0]) == ChapterSteps + 1);
    return steps[Step()];
}
const wchar_t *Quest::Hint() const
{
    if (Terminal())
        return L"";
    if (IsInspection())
        return L"금빛 표식 가까이에서 E로 현장을 확인하세요. 대화는 SPACE로 넘깁니다.";
    if (Hunting())
        return L"Space 검 공격 · F 화의 둔화/약화 지원. 의뢰 수락 이후의 처치만 셉니다.";
    if (stage_ == Stage::EscortFamily)
        return L"미엘이 따라올 수 있도록 기다리며 금빛 집결지로 가세요. 순간 이동만으로 구조되지 않습니다.";
    if (stage_ == Stage::FindFamily)
        return L"미엘에게 E로 말을 거세요. 완전히 탈색된 에르나는 돌아오지 않습니다.";
    if (stage_ == Stage::ContinueAttack)
        return L"휘: 손끝이… 그래도 아직 검은 잡을 수 있네. / Space로 마지막 공격.";
    if (Cavern())
        return L"작은 돌과 연결된 본체다. 가까이 다가가 바라보며 Space. 마법은 통하지 않는다.";
    return L"WASD 이동 · E 대화/획득 · Space 검 · F 화 · P 기록 · J 수첩 · 금빛 표식은 현재 이야기의 목적지";
}
int Quest::TargetNpc() const
{
    if (stage_ == Stage::MeetFisher)
        return Fisher;
    switch (stage_)
    {
    case Stage::VisitBakery:
        return 1;
    case Stage::PackForRoad:
        return 5;
    case Stage::HearPortPriest:
        return 36;
    case Stage::GetPortPass:
        return 24;
    case Stage::HelpHerbalist:
        return 57;
    case Stage::HearForestKeeper:
        return 40;
    case Stage::InspectArchive:
        return 73;
    case Stage::PrepareCaravan:
        return 64;
    case Stage::VisitMineHealer:
        return 96;
    case Stage::CollectLamp:
        return 85;
    default:
        break;
    }
    switch (stage_)
    {
    case Stage::MeetBroker:
    case Stage::ClaimHunt:
        return Inn;
    case Stage::MeetJeweler:
        return Jeweler;
    case Stage::FindNextWork:
    case Stage::ClaimGift:
        return Sailor;
    case Stage::MeetChild:
    case Stage::FindFamily:
    case Stage::CompareRecords:
        return Child;
    case Stage::CheckWarning:
        return Guard;
    case Stage::VisitCleric:
        return ForestCleric;
    case Stage::MeetScholar:
    case Stage::LearnOrigin:
        return Scholar;
    case Stage::TraceTrade:
        return Trader;
    case Stage::MeetMiner:
        return Miner;
    case Stage::RepairSword:
        return Smith;
    default:
        return -1;
    }
}
Scene::Position Quest::CrystalPosition(int i) const
{
    static const Scene::Position points[] = {{-6, -81}, {3, -80}, {6, -85}, {0, -86}};
    return WorldLayout::FromLegacy(points[std::clamp(i, 0, 3)]);
}
int Quest::CrystalHealth(int i) const
{
    return i == 3 ? coreHealth_ : clusters_.at(size_t(i));
}
Scene::Position Quest::TargetPoint() const
{
    switch (stage_)
    {
    case Stage::InspectDock:
        return WorldLayout::Place(0, {10, -1});
    case Stage::InspectCargo:
        return WorldLayout::Place(1, {14, -8});
    case Stage::InspectWaterwheel:
        return WorldLayout::Place(2, {8, 2});
    case Stage::CheckGuild:
        return WorldLayout::Place(3, {0, 13});
    case Stage::InspectOreYard:
        return WorldLayout::Place(4, {12, -7});
    default:
        break;
    }
    switch (stage_)
    {
    case Stage::HuntRoad:
        return WorldLayout::Place(0, {-10, 27});
    case Stage::HuntPort:
        return WorldLayout::Place(1, {-22, 0});
    case Stage::RecordLake:
        return WorldLayout::FromLegacy({10, -5});
    case Stage::NextVillage:
        return WorldLayout::Plaza(1);
    case Stage::RecordHarbor:
        return WorldLayout::Place(1, {14, -5});
    case Stage::VisitForest:
        return WorldLayout::Plaza(2);
    case Stage::RecordFlowers:
        return WorldLayout::FromLegacy({-69, -11});
    case Stage::EscortFamily:
        return WorldLayout::FromLegacy({-72, 18});
    case Stage::RecordStillness:
        return WorldLayout::FromLegacy({-69, -16});
    case Stage::VisitArchive:
        return WorldLayout::Plaza(3);
    case Stage::RecordArchive:
        return WorldLayout::FromLegacy({-10, 77});
    case Stage::NextMine:
        return WorldLayout::Plaza(4);
    case Stage::RecordMine:
        return WorldLayout::FromLegacy({-10, -47});
    case Stage::EnterCavern:
        return WorldLayout::FromLegacy({-10, -76});
    case Stage::FindCore:
        return WorldLayout::FromLegacy({-6, -81});
    case Stage::DestroyClusters:
        for (int i = 0; i < 3; ++i)
            if (clusters_[size_t(i)] > 0)
                return CrystalPosition(i);
        return CrystalPosition(3);
    case Stage::AttackCore:
    case Stage::ContinueAttack:
        return CrystalPosition(3);
    default:
        return WorldLayout::FromLegacy({0, 2});
    }
}
Village::Phase Quest::RequiredPhase() const
{
    if (stage_ >= Stage::VisitCleric)
        return Village::Phase::Stillness;
    if (stage_ >= Stage::FindFamily)
        return Village::Phase::Evacuation;
    if (stage_ >= Stage::CheckWarning)
        return Village::Phase::Warning;
    return Village::Phase::Daily;
}
std::wstring Quest::Dialogue(int npc, Village::Phase) const
{
    if (stage_ == Stage::VisitBakery && npc == 1)
        return L"오렌: 빵을 부두 관리인에게 전해주겠나? 용병도 길을 떠나기 전엔 밥이 필요하지. / 휘: "
               L"단단하면 방패로도 쓰겠습니다. / 오렌: 오늘 것은 먹어도 돼."
               L" / 오렌: 선착장에 들르면 밧줄과 등불을 어디서 챙기는지도 봐 둬. 이 마을은 호수로 먹고살지만 "
               L"떠나는 길은 서쪽 숲으로 이어져. / 휘: 길을 익혀 두면 돌아오는 손님 짐도 맡을 수 있겠군요. / "
               L"오렌: 소개장은 로제가 챙겨 줄 거야. 급할수록 한 끼는 먹고 가.";
    if (stage_ == Stage::PackForRoad && npc == 5)
        return L"로제: 부두 인계 확인됐어. 운송 보수 네 닢과 청파도로 가는 소개장이야. 다음 일은 항구에서 "
               L"찾아봐. / 휘: 일과 저녁이 함께 이어지는 길이면 좋겠네요."
               L" / 로제: 청파도에서는 바다 사제와 하역 인부에게 먼저 물어봐. 물건이 어디서 와서 누구에게 "
               L"가는지 아는 사람들이야. / 휘: 소개장보다 그런 말이 더 쓸모 있겠네요. 화, 이번에는 상자 "
               L"위에서 자지 마. / 로제: 서쪽 길 바깥 마물만 조심해. 항구 사람들도 먹고살기 바쁜 건 우리와 "
               L"같아.";
    if (stage_ == Stage::HearPortPriest && npc == 36)
        return L"루메: 저 작은 돌은 멀리 떠나는 사람의 무사 귀환을 비는 선물이 됐어요. 배를 기다리는 사람도 "
               L"하루를 버티니까요. / 휘: 그런 이야기는 가격표에 없더군요."
               L" / 루메: 장신구를 받는 사람의 얼굴을 보면 알 수 있죠. 저마다 작은 약속 하나씩을 달고 다니는 "
               L"셈이에요. / 휘: 돌이 없던 때에도 선물은 주고받았겠죠. / 루메: 물론이죠. 다만 요즘은 덜 "
               L"지친다는 말까지 더해져 더 멀리 퍼지고 있어요. 이곳에서 만들어진 것은 아니랍니다.";
    if (stage_ == Stage::GetPortPass && npc == 24)
        return L"카이: 화물 표식과 납품처가 맞군. 조사 보수 네 닢이야. 북쪽 녹엽에 약초 운송 일감이 있어. / "
               L"휘: 이번엔 발밑에 흙이 있는 곳으로 가죠, 화."
               L" / 카이: 녹엽까지는 북쪽 길 하나야. 해안을 되짚어 다른 마을을 거칠 필요는 없어. 수호목과 "
               L"물레방아가 보이면 제대로 온 거지. / 휘: 소개받은 사람 이름도 적어 두죠. / 카이: 사람들은 그 "
               L"돌 덕에 일이 편해졌다고 해. 경비인 내 일은 그 말보다 실제 길 상태를 확인하는 거고.";
    if (stage_ == Stage::HelpHerbalist && npc == 57)
        return L"에르나: 물레방아에서 약초 상자가 젖지 않았는지 살펴봐 줄래요? 보수는 미리 드릴게요. "
               L"돌아오면 미엘 그림도 봐주세요. / 휘: 확인만 하는 일이라면 자신 있죠."
               L" / 에르나: 물레방아와 공방은 이웃들이 번갈아 맡아요. 약초가 필요한 집은 돈이 모자라도 먼저 "
               L"챙기고요. / 휘: 덕분에 제 일감도 사라지지 않겠군요. / 에르나: 그렇겠네요. 평범한 확인 한 "
               L"번이 누군가의 저녁을 편하게 하니까요. 미엘은 큰 나무 아래에서 기다릴 거예요.";
    if (stage_ == Stage::HearForestKeeper && npc == 40)
        return L"하엘: 여관 방을 나눠 쓰기로 했어요. 떠나는 사람의 길도, 남은 사람의 저녁도 이어져야죠. / "
               L"휘: 에르나가 부탁했던 상자는 무사했습니다. 그 말은 꼭 남기고 싶었어요."
               L" / 하엘: 미엘에게 오늘 무엇을 먹었는지, 잠은 잤는지부터 물어볼게요. 모든 걸 한 번에 "
               L"이해하라고 할 수는 없으니까. / 휘: 제가 적은 그림과 말도 남겨 두겠습니다. / 하엘: 에르나를 "
               L"되돌릴 수는 없어도, 함께 살았던 하루를 잊지 않게 해 주겠죠. 다음 마을로 가는 길도 열어 "
               L"둘게요.";
    if (stage_ == Stage::InspectArchive && npc == 73)
        return L"아델라: 여기에는 물건값보다 사람 이름이 많아요. 광산 인부와 선원, 가족의 선물까지요. 오래된 "
               L"문헌과 지금의 기록을 함께 보세요. / 휘: 장부의 한 줄이 누군가에겐 하루였군요."
               L" / 아델라: 기록관 옆 조합 장부에는 실제 운송 표식이 있어요. 먼저 읽은 이야기와 비교해 "
               L"보세요. / 휘: 빠진 이름이 없는지도 보겠습니다. / 아델라: 누구를 범인으로 정하기 전에 "
               L"사람들이 왜 물건을 주고받았는지 알아야 해요. 예쁜 선물과 덜 고된 하루를 바라던 "
               L"이름들이니까요.";
    if (stage_ == Stage::PrepareCaravan && npc == 64)
        return L"자히르: 베르겐에서 내려온 짐이 맞아. 대조한 품삯 네 닢이네. 다음 고개를 넘으면 광부들을 "
               L"만날 거야. / 휘: 알겠습니다. 다음 길도 걸어서 확인하죠."
               L" / 자히르: 산길에서는 보급을 마지막에 몰아서 챙기지 마. 광석 야적장, 성소, 대장간 순서로 "
               L"사람들을 만나면 마을 사정도 알게 될 걸세. / 휘: 이번 길에서는 보수보다 확인할 것이 많군요. "
               L"/ 자히르: 그래도 길 위 사람에게 물과 잠자리는 필요하지. 소개장은 여기 있네. 뒷마을을 다시 "
               L"오갈 일은 없어.";
    if (stage_ == Stage::VisitMineHealer && npc == 96)
        return L"리다: 돌 덕분에 덜 지친다는 말은 거짓이 아니었어요. 그래서 다들 일을 더 했죠. 피로가 없다고 "
               L"몸이 쉬지 않아도 되는 건 아닌데. / 휘: 돌아오면 쉬는 일부터 부탁해야겠군요."
               L" / 리다: 광부들은 가족을 먹여 살리려고 갱도에 들어갔어요. 좋은 돌이라고 나눠 준 마음까지 "
               L"거짓이었다고 할 수는 없죠. / 휘: 그 마음과 벌어진 일을 함께 기억하겠습니다. / 리다: 노아가 "
               L"검을 보고 있어요. 출발하기 전엔 보급상에게 등불도 받아요. 돌아와서 식사할 자리는 남겨 "
               L"둘게요.";
    if (stage_ == Stage::CollectLamp && npc == 85)
        return L"마르타: 확인한 물자 수당 네 닢과 등불이야. 갱도에선 빛을 아끼지 마. 돌아오면 따뜻한 수프가 "
               L"있어. / 휘: 그 약속은 기억해 두겠습니다."
               L" / 마르타: 한 상자에 든 광석도 꺼내는 손은 제각각이더라. 누가 어디까지 들어갔는지는 로한이 "
               L"제일 잘 알아. / 휘: 길과 돌아올 곳은 확인했습니다. / 마르타: 그렇다면 됐어. 영웅이 되라는 "
               L"말은 안 해. 자기 발로 돌아오라는 말이면 충분하지. / 휘: 그쪽이 제 직업에도 어울리네요.";
    if (npc == Inn)
    {
        if (stage_ == Stage::MeetBroker)
            return L"마렌: 어머, 또 왔니? 며칠이나 머물려고? 일단 밥부터 먹어. 숲길 마물 두 마리를 정리하면 "
                   L"열다섯 닢이야. / 휘: 주머니 사정에 따라 다르겠죠. 화 간식도 부탁합니다.";
        if (stage_ == Stage::ClaimHunt)
            return L"마렌: 약속한 보수야. 오르벤이 새 목걸이를 선물 받았대. / 휘: 오늘 식비는 해결. 화, 해 "
                   L"지기 전에 호수나 그리자.";
    }
    if (npc == Fisher)
        return L"오르벤: 선물 받은 돌 덕인지 허리가 좀 가볍구먼. 고기를 잡으려 낚시하는 게 아니야. 그냥 여기 "
               L"앉아 있는 시간이 좋은 거지. / 휘: 화는 물고기 대신 자기 얼굴을 잡겠답니다.";
    if (npc == Jeweler)
        return L"리네: 예쁘기만 한 게 아니라 피로도 풀어준다니까요! 심한 상처를 고치는 건 아니고요. / 휘: "
               L"돈도 벌어다 줍니까? / 리네: 그랬으면 제가 여기서 일하고 있겠어요?";
    if (npc == Sailor)
    {
        if (stage_ == Stage::FindNextWork)
            return L"테오: 아버지 목걸이를 살 돈을 모아요. 항구로 오는 길의 마물 둘만 부탁해요. / 휘: "
                   L"아저씨라 부르면 위험수당이 붙는다? 화, 그 돌은 간식이 아니야.";
        if (stage_ == Stage::ClaimGift)
            return L"테오: 이제 아버지께 선물할 수 있어요. 약속한 열 닢이에요! / 휘: 나보다 돈을 열심히 "
                   L"모으네. 제법 크게 될 녀석이야.";
    }
    if (npc == Child)
    {
        if (stage_ == Stage::MeetChild)
            return L"미엘: 나도 그림에 넣어줘! 화도 같이! 모델료는 도토리 세 개! / 휘: 아주 비싼 분이셨네. / "
                   L"에르나: 아픈 사람 곁에 있어 주는 일도 필요하지요.";
        if (stage_ == Stage::FindFamily)
            return L"미엘: 엄마가… 움직이지 않아. / 휘: 미엘, 내 망토만 보고 따라와. 화, 오늘은 간식보다 "
                   L"사람이 먼저다.";
        if (stage_ == Stage::CompareRecords)
            return L"미엘: 우리 엄마도 그려주면 안 돼? / 휘: …그래. 기억나는 대로 그려보자. / 화는 멈춘 숲의 "
                   L"작은 돌에서 비슷한 마력을 느끼고 휘의 품에 바짝 붙는다.";
    }
    if (npc == Herbalist)
        return L"에르나: 작은 돌은 피로를 덜어줄 뿐이에요. 약초와 돌봄을 대신하지는 못하죠. 미엘은 저처럼 "
               L"약초사가 되고 싶대요.";
    if (npc == Guard)
        return L"파수꾼: 보통은 잎이 바랜 뒤 대피할 시간이 있었어. 그런데 이번에는… 벌써 멈췄다! / 휘: "
               L"위험수당 얘기는 나중에. 사람부터 빼요!";
    if (npc == ForestCleric)
        return L"돌봄 담당자: 미엘이 도착했군요. 에르나는 마지막 모습 그대로… 돌아올 수 없어요. / 휘: 그 "
               L"애가 기억하는 이야기를 적어 두겠습니다.";
    if (npc == Scholar)
    {
        if (stage_ == Stage::MeetScholar)
            return L"엘리안: 옛 귀족들은 소량의 돌에 흡수를 제한하는 제약을 걸었지. 회복과 장수를 "
                   L"독점했다네. 지식은 잊혔고 전설만 남았어. 지금의 재해와 관계가 있는지는 몰랐네.";
        if (stage_ == Stage::LearnOrigin)
            return L"휘는 문헌과 화의 반응을 대조한다. 돌은 색을 흡수해 지하 본체로 보냈고, 드물게 그 "
                   L"수정에서 소환수가 태어났다. 화도 그중 하나다. / 휘: 어디서 왔든 지금 옆에 있다는 건 "
                   L"같지. 이번 길은 보수 없이 가보자.";
    }
    if (npc == Trader)
        return L"바르크: 베르겐 광부 로한이 발견한 돌이야. 싸고 예쁘고 일을 덜 고되게 해주니 팔았지. / 휘는 "
               L"돌이 퍼진 길과 급속 탈색 지역을 수첩에서 대조한다. 누구도 재앙을 의도하지 않았다.";
    if (npc == Miner)
        return L"로한: 작은 돌이 가득한 공간을 우연히 찾았어. 허리가 덜 아프더라고. 덕분에 우리도 먹고살 "
               L"만해졌지. 더 깊은 곳? 거긴 가본 적 없어. / 휘: 길만 알려주시면 됩니다.";
    if (npc == Smith)
        return L"노아: 칼 상태가 엉망이네. 돌아오면 또 점검해줄게. / 휘: 그럼 수리비는 돌아와서 한꺼번에… / "
               L"노아: 그건 안 돼. / 휘는 검을 받아 든다. 돌아오면 따뜻한 음식부터 먹을 생각이었다.";
    return {};
}
void Quest::Talk(int npc, bool frozen, Village::Phase phase, int kills)
{
    if (npc < 0 || frozen || Terminal())
        return;
    if (npc != TargetNpc())
        return;
    switch (stage_)
    {
    case Stage::PackForRoad:
    case Stage::GetPortPass:
    case Stage::HelpHerbalist:
    case Stage::PrepareCaravan:
    case Stage::CollectLamp:
        Award(4, 8);
        Advance();
        break;
    case Stage::MeetBroker:
    case Stage::FindNextWork:
        killBaseline_ = kills;
        huntKills_ = 0;
        Advance();
        break;
    case Stage::ClaimHunt:
        Award(15, 30);
        Advance();
        break;
    case Stage::ClaimGift:
        Award(10, 20);
        Advance();
        break;
    case Stage::CheckWarning:
        if (phase >= Village::Phase::Warning)
            Advance();
        break;
    case Stage::FindFamily:
        if (phase >= Village::Phase::Evacuation)
            Advance();
        break;
    default:
        Advance();
        break;
    }
}
bool Quest::IsInspection() const
{
    switch (stage_)
    {
    case Stage::InspectDock:
    case Stage::InspectCargo:
    case Stage::InspectWaterwheel:
    case Stage::CheckGuild:
    case Stage::InspectOreYard:
        return true;
    default:
        return false;
    }
}
std::wstring Quest::Inspect(Scene::Position player)
{
    if (!IsInspection() || Distance(player, TargetPoint()) > 2.3f)
        return {};
    std::wstring note;
    switch (stage_)
    {
    case Stage::InspectDock:
        note = L"부두 관리인의 인수 표식과 식량 상자가 맞는다. 빵은 아직 따뜻하다. 서쪽 길에 오를 수 있겠다.";
        break;
    case Stage::InspectCargo:
        note = L"화물에는 아르덴 상인 조합과 베르겐 광산의 표식이 함께 찍혀 있다. 장신구에 쓰이는 작은 돌도 "
               L"같은 배로 온다.";
        break;
    case Stage::InspectWaterwheel:
        note =
            L"약초 상자는 마른 선반 위에 있다. 에르나에게 전할 말이 생겼다. 미엘과 그림을 그린 뒤 알려주자.";
        break;
    case Stage::CheckGuild:
        note = L"광산에서 나온 작은 돌이 항구와 숲 마을로 옮겨졌다. 누군가의 고의가 아니라 평범한 거래가 "
               L"이어진 길이다.";
        break;
    case Stage::InspectOreYard:
        note = L"등불과 붕대가 부족한 작업장의 명세다. 광부들은 돌의 도움으로 더 오래 일했다. 살아 있는 "
               L"사람들의 이야기를 먼저 들어두자.";
        break;
    default:
        return {};
    }
    Advance();
    Profiler::Event("journey_site_inspected", StageKey());
    return note;
}
int Quest::Record(Site site, Village::Phase phase)
{
    static const Stage stages[] = {Stage::RecordLake,      Stage::RecordHarbor,  Stage::RecordFlowers,
                                   Stage::RecordStillness, Stage::RecordArchive, Stage::RecordMine};
    int page = int(site);
    if (page < 0 || page >= PageTotal || stage_ != stages[page] ||
        (site == Site::Stillness && phase != Village::Phase::Stillness))
        return -1;
    pages_[size_t(page)] = true;
    Advance();
    Profiler::Event("journey_page_unlocked", std::to_string(page));
    return page;
}
float Quest::Fade() const
{
    if (Terminal())
        return 1;
    return stage_ == Stage::ContinueAttack ? .35f + (96 - coreHealth_) / 96.f * .65f : 0;
}
bool Quest::Strike(Scene::Position player, Scene::Position facing, bool magic)
{
    Profiler::Scope scope("crystal_combat");
    if (!Cavern() || Terminal() || strikeCooldown_ > 0)
        return false;
    if (magic)
    {
        Profiler::Event("crystal_magic_resisted", "physical_attack_required");
        return false;
    }
    int target = 3;
    if (stage_ == Stage::DestroyClusters)
    {
        target = -1;
        for (int i = 0; i < 3; ++i)
            if (clusters_[size_t(i)] > 0 && Distance(player, CrystalPosition(i)) < 1.9f)
            {
                target = i;
                break;
            }
    }
    if (target < 0 ||
        (stage_ != Stage::DestroyClusters && stage_ != Stage::AttackCore && stage_ != Stage::ContinueAttack))
        return false;
    auto goal = CrystalPosition(target);
    if (Distance(player, goal) > 1.9f ||
        (goal.x - player.x) * facing.x + (goal.y - player.y) * facing.y < -.1f)
        return false;
    strikeCooldown_ = .42f;
    if (target < 3)
    {
        clusters_[size_t(target)] = std::max(0, clusters_[size_t(target)] - 12);
        if (std::all_of(clusters_.begin(), clusters_.end(), [](int hp) { return hp == 0; }))
            Advance();
    }
    else
    {
        coreHealth_ = std::max(0, coreHealth_ - 12);
        if (stage_ == Stage::AttackCore && coreHealth_ <= 48)
            Advance();
        if (coreHealth_ == 0)
            Advance();
    }
    Profiler::Event("crystal_physical_hit", std::to_string(target));
    return true;
}
void Quest::Update(float dt, Scene::Position player, Village::Phase phase, int kills, bool rescued)
{
    Profiler::Scope scope("journey_update");
    dt = std::clamp(dt, 0.f, .1f);
    strikeCooldown_ = std::max(0.f, strikeCooldown_ - dt);
    if (stage_ == Stage::CoreDestroyed || stage_ == Stage::Ending)
    {
        endingTime_ += dt;
        if (stage_ == Stage::CoreDestroyed && endingTime_ >= 1.2f)
            Advance();
        if (stage_ == Stage::Ending && endingTime_ >= 11.2f)
            Advance();
        return;
    }
    if (Hunting())
    {
        huntKills_ = std::clamp(kills - killBaseline_, 0, 2);
        if (huntKills_ == 2)
            Advance();
    }
    bool arrival = stage_ == Stage::NextVillage || stage_ == Stage::VisitForest ||
                   stage_ == Stage::VisitArchive || stage_ == Stage::NextMine ||
                   stage_ == Stage::EnterCavern || stage_ == Stage::FindCore;
    if (arrival && Distance(player, TargetPoint()) < 2.5f)
        Advance();
    if (stage_ == Stage::EscortFamily && rescued && phase >= Village::Phase::Evacuation &&
        Distance(player, TargetPoint()) < 4)
        Advance();
}
const wchar_t *Quest::PageTitle(int page)
{
    static const wchar_t *titles[] = {L"리운드 · 호숫가의 하루", L"청파도 · 작은 선물",
                                      L"녹엽 · 미완성 그림",     L"녹엽 · 기억나는 대로",
                                      L"아르덴 · 오래된 전설",   L"베르겐 · 돌아올 풍경"};
    return titles[std::clamp(page, 0, PageTotal - 1)];
}
const wchar_t *Quest::PageNote(int page) const
{
    static const wchar_t *notes[] = {
        L"물고기는 한 마리도 못 잡았다. 화는 물에 비친 자기 얼굴을 잡으려 했다. 오르벤의 목걸이는 그저 작은 "
        L"선물로 보였다.",
        L"배를 타고 세상을 돌고 싶다는 꼬맹이를 만났다. 아버지 목걸이를 살 돈을 모았다. 돌은 피로를 "
        L"덜어줬고, 그 마음은 진짜였다.",
        L"도토리 세 개를 받고 미엘과 화를 그렸다. 미엘은 엄마 같은 약초사가 되고 싶다고 했다. 아직 그림은 "
        L"끝나지 않았다.",
        L"에르나는 약초를 건네던 자세로 멈췄다. 미엘은 살아 있다. 사람들의 이야기를 그림 곁에 적는다. 수첩이 "
        L"되돌릴 수 있는 것은 없다.",
        L"작은 돌은 색을 본체로 보냈다. 옛 제약은 잊혔고 누구도 재앙을 바라지 않았다. 화도 그 수정에서 "
        L"태어났다. 어디서 왔든 내 옆의 친구다. 이 기록은 아직 나만의 것이다.",
        L"로한은 마을이 살기 좋아졌다고 웃었다. 노아는 돌아오면 검을 다시 봐준다고 했다. 돌아오면 따뜻한 "
        L"음식부터 먹어야겠다."};
    return notes[std::clamp(page, 0, PageTotal - 1)];
}
bool Quest::RunTests(std::string &report)
{
    Quest q;
    auto check = [&](bool ok, const char *name) {
        if (!ok)
            report += std::string("FAIL: v3 ") + name + "\n";
        return ok;
    };
    q.Talk(88, false, Village::Phase::Daily);
    if (!check(q.Step() == 0, "out-of-order gate"))
        return false;
    q.Talk(0, true, Village::Phase::Daily);
    if (!check(q.Step() == 0, "frozen interaction"))
        return false;
    int kills = 10;
    for (int budget = 0; budget < 100 && !q.Complete(); ++budget)
    {
        auto stage = q.Current();
        if (q.Hunting())
        {
            kills += 2;
            q.Update(.1f, q.TargetPoint(), q.RequiredPhase(), kills);
        }
        else if (q.IsInspection())
        {
            auto before = q.Current();
            if (!check(q.Inspect({999, 999}).empty() && q.Current() == before, "inspection range gate"))
                return false;
            q.Inspect(q.TargetPoint());
        }
        else if (q.TargetNpc() >= 0)
        {
            q.Talk(q.TargetNpc(), false, q.RequiredPhase(), kills);
        }
        else if (stage == Stage::RecordLake || stage == Stage::RecordHarbor ||
                 stage == Stage::RecordFlowers || stage == Stage::RecordStillness ||
                 stage == Stage::RecordArchive || stage == Stage::RecordMine)
        {
            Site site = stage == Stage::RecordLake        ? Site::Lake
                        : stage == Stage::RecordHarbor    ? Site::Harbor
                        : stage == Stage::RecordFlowers   ? Site::Flowers
                        : stage == Stage::RecordStillness ? Site::Stillness
                        : stage == Stage::RecordArchive   ? Site::Archive
                                                          : Site::Mine;
            q.Record(site, q.RequiredPhase());
        }
        else if (stage == Stage::DestroyClusters || stage == Stage::AttackCore ||
                 stage == Stage::ContinueAttack)
        {
            auto target = q.TargetPoint();
            auto hero = Scene::Position{target.x - 1, target.y};
            int health = q.CoreHealth();
            if (!check(!q.Strike(hero, {1, 0}, true) && health == q.CoreHealth(), "magic resistance"))
                return false;
            if (!check(!q.Strike({90, 90}, {1, 0}), "attack range"))
                return false;
            q.Update(.1f, hero, q.RequiredPhase(), kills, true);
            for (int i = 0; i < 5; ++i)
                q.Update(.1f, hero, q.RequiredPhase(), kills, true);
            q.Strike(hero, {1, 0});
        }
        else if (q.Terminal())
        {
            for (int i = 0; i < 120; ++i)
                q.Update(.1f, {}, Village::Phase::Stillness, kills, true);
        }
        else
            q.Update(.1f, q.TargetPoint(), q.RequiredPhase(), kills, true);
    }
    auto reward = q.TakeReward();
    if (!check(q.Complete() && q.PageCount() == 6 && q.CoreHealth() == 0 && q.Fade() == 1 &&
                   q.ContractsCompleted() == 7 && reward.coins == 45 && q.TakeReward().coins == 0,
               "full progression and one-time rewards"))
        return false;
    q.Talk(0, false, Village::Phase::Stillness, kills);
    if (!check(!q.HasObjective() && !q.RepeatableActive(), "ending has no postgame"))
        return false;
    report += "PASS: v3 six records, five-region causality, physical-only crystals, irreversible Hwi fade, "
              "ending and one-time rewards.\n";
    return true;
}
} // namespace Journey
