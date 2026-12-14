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
struct InspectionSite
{
    Stage stage;
    int village;
    Scene::Position offset;
    const wchar_t *title;
    const wchar_t *note;
};

constexpr InspectionSite InspectionSites[] = {
    {Stage::InspectDock,
     0,
     {10, -1},
     L"선착장 식량 상자",
     L"휘: 밧줄 손질반 몫에 빵 네 개. 화 몫은 없대. 자, 사람들 돌아올 길부터 치우자."},
    {Stage::InspectCargo,
     1,
     {14, -8},
     L"부두 화물 표식",
     L"휘: 상자마다 아르덴의 인장이 찍혀 있고, 출발지는 베르겐이다. 작은 돌도 밀가루나 천과 같은 배로 "
     L"들어오는군."},
    {Stage::InspectWaterwheel,
     2,
     {8, 2},
     L"물레방아 약초 선반",
     L"휘: 마른 자루는 위쪽으로 옮겼다. 아래 자루엔 ‘미엘 감기약, 저녁에 챙길 것’이라고 쓰여 있다."},
    {Stage::CheckGuild,
     3,
     {0, 13},
     L"상인 조합 운송 장부",
     L"휘: 베르겐에서 아르덴으로, 항구와 녹엽까지. 전부 평범한 거래라 누가 몇 개를 찼는지는 장부에 없다."},
    {Stage::InspectOreYard,
     4,
     {12, -7},
     L"광석 야적장 물자판",
     L"휘: 기름 두 통, 붕대 세 묶음. 작은 돌을 나눈 뒤 작업반 주문에서 등불만 두 배가 됐다. 다들 더 늦게까지 "
     L"일했나 봐."},
    {Stage::ReadShoreGauge,
     0,
     {10, -3},
     L"선착장 수위표",
     L"휘: 물이 닿는 곳엔 금을 긋고, 색이 옅어진 곳엔 못을 박았네. 어제 날짜 옆에는 붉은 끈이 아직 묶여 "
     L"있다. / "
     L"휘: ‘못을 넘으면 종을 두 번. 그다음 아이부터 광장으로.’ 물이 불어날 때 쓰는 표시는 아니군. / "
     L"휘: 화, 저 글씨도 그림 옆에 남겨 두자. 호수에선 물만 지켜보는 줄 알았는데."},
    {Stage::CheckGiftDisplay,
     1,
     {3, 9},
     L"장신구 시장 진열대",
     L"휘: ‘새벽 그물질 끝나고 아버지 드릴 것.’ ‘엄마 손목이 덜 뻐근했으면.’ 가격표 뒷면에 다들 사연을 "
     L"적었네. / "
     L"휘: 맨 아래에 리네 글씨가 있다. ‘피로가 덜해도 다친 몸이 나은 건 아닙니다.’ / "
     L"휘: 테오 이름표는 비어 있어. 선물을 고르는 일보다 먼저 부탁할 게 있는 모양이군."},
    {Stage::ReadShelterBoard,
     2,
     {-4, 11},
     L"녹엽 대피 게시판",
     L"휘: 흰 끈은 확인이 끝난 집, 파란 끈은 대피할 때 누군가 데리러 가야 하는 집. 촛불을 켠 이끼 이정석을 "
     L"지나 수호목까지 가면 집결지다. / "
     L"휘: 미엘은 제 이름 옆에 에르나 대신 꽃을 그려 놨네. 자기 집은 물레방아 쪽이 아니라 꽃길 안쪽이라고. / "
     L"휘: 종이 울리기 전에 기억해 두자. 지금은 약속한 그림부터."},
    {Stage::ExamineCrystalSetting,
     3,
     {-8, -5},
     L"기록관의 옛 회복 장치",
     L"휘: 장부의 최신 장신구는 돌이 그대로 드러나 있다. 이 옛 장치는 돌을 두 겹으로 감싸고, 닫는 시각까지 "
     L"적어 뒀네. / "
     L"휘: 화야, 여기 남은 색은 받침을 따라 한쪽으로만 번졌어. 돌마다 따로 사라진 게 아닐 수도 있겠군. / "
     L"휘: 엘리안에게 이 모양을 보여 주자. 네가 왜 이 앞에 멈췄는지도 같이."},
    {Stage::ReadShiftBoard,
     4,
     {-10, -14},
     L"갱도 교대 기록",
     L"휘: 처음엔 ‘돌을 차고 더 오래 일했다.’ 그다음부터 이름이 하나씩 줄어든다. 마지막 줄은 돌아온 시각 "
     L"없이 비어 있어. / "
     L"휘: 오래된 갱도는 바로 아래로 이어진다. 빛은 그 안쪽에서 올라오는데, 돌 주변의 나무엔 색이 남아 있지 "
     L"않군. / "
     L"휘: 화, 네가 앞에서 길을 비춰 줘. 안에서 만나거든 내 검이 닿을 곳만 보여 주면 돼."},
};

const InspectionSite *FindInspection(Stage stage)
{
    for (const auto &site : InspectionSites)
        if (site.stage == stage)
            return &site;
    return nullptr;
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
                                 "shore_watch_marks",
                                 "rubel_sketch",
                                 "prepare_westbound_contract",
                                 "travel_seiren",
                                 "jewelry_trend",
                                 "inspect_harbor_cargo",
                                 "hear_harbor_life",
                                 "harbor_gift_tags",
                                 "teo_gift_job",
                                 "seiren_hunt",
                                 "gift_delivered",
                                 "harbor_sketch",
                                 "harbor_departure_report",
                                 "travel_silver",
                                 "miel_meeting",
                                 "herbalist_local_job",
                                 "inspect_forest_herbs",
                                 "forest_shelter_board",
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
                                 "archive_crystal_setting",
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
                                 "mine_shift_board",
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
                                     L"리운드 · 선착장의 수위표와 감시 표식 살피기",
                                     L"호수 옆에서 P로 휘와 화의 하루 기록",
                                     L"리운드 · 로제에게 물자 운송 보수를 받고 서쪽 길 준비",
                                     L"청파도 광장으로 이동",
                                     L"장신구 제작자 리네와 대화",
                                     L"청파도 · 부두 창고 앞에서 E로 화물 표식 확인",
                                     L"청파도 · 바다 사제 루메에게 항구의 생활 듣기",
                                     L"청파도 · 시장 진열대에서 작은 돌의 선물표 읽기",
                                     L"테오에게 아버지의 선물 이야기 듣기",
                                     L"항구로 이어지는 길의 마물 두 마리 토벌",
                                     L"테오에게 보고하고 선물 전달 돕기",
                                     L"청파도 기록 지점에서 P로 항구 그리기",
                                     L"청파도 · 카이에게 화물 조사 보고 후 북쪽 길 안내받기",
                                     L"녹엽 광장으로 이동",
                                     L"미엘과 에르나 만나기",
                                     L"녹엽 · 에르나에게 물레방아 약초 운송 일감 받기",
                                     L"녹엽 · 물레방아 곁에서 E로 약초 상자 확인",
                                     L"녹엽 · 약초집 앞 대피 게시판에서 집결지 확인",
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
                                     L"아르덴 · 기록관 앞 옛 회복 장치에서 봉인 흔적 조사",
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
                                     L"베르겐 · 갱도 초소에서 마지막 교대 기록 읽기",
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
        return L"E 현장 확인";
    if (Hunting())
        return L"SPACE 검 · F 화의 지원";
    if (stage_ == Stage::RecordLake || stage_ == Stage::RecordHarbor || stage_ == Stage::RecordFlowers ||
        stage_ == Stage::RecordStillness || stage_ == Stage::RecordArchive || stage_ == Stage::RecordMine)
        return L"P 풍경 기록 · J 수첩";
    if (stage_ == Stage::EscortFamily)
        return L"미엘과 함께 집결지로 이동";
    if (Cavern())
        return L"가까이에서 SPACE 검 공격";
    return TargetNpc() >= 0 ? L"E 대화 · SPACE 다음 말" : L"금빛 표식을 따라 이동";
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
    if (const auto *site = FindInspection(stage_))
        return WorldLayout::Place(site->village, site->offset);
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
std::wstring Quest::Dialogue(int npc, Village::Phase phase) const
{
    // Story revelations belong to their active conversation; incidental visits retain local daily dialogue.
    if (npc != TargetNpc())
    {
        if (npc == Inn && stage_ == Stage::HuntRoad)
            return L"마렌: 빵은 잘 전했니? 숲길의 마물 둘을 정리하면 여기로 돌아와. / 휘: 다녀오겠습니다. "
                   L"화, 빵 부스러기는 그만 찾고.";
        if (npc == Sailor && stage_ == Stage::HuntPort)
            return L"테오: 아버지가 돌아오기 전에 목걸이를 준비하고 싶어요. 길은 괜찮을까요? / 휘: 내가 먼저 "
                   L"보고 올게. 넌 여기서 기다려.";
        return {};
    }
    switch (stage_)
    {
    case Stage::MeetBroker:
        return L"마렌: 낯익은 망토네. 오늘도 일거리를 찾니? 숲길 마물 둘에 열다섯 닢이야. / 휘: 받겠습니다. "
               L"두 사람 저녁값이면 충분하겠네요. / 마렌: 화까지 둘이지? 먼저 오렌네 빵을 부두에 좀 전해 줘. "
               L"배고픈 채로 검부터 뽑지 말고.";
    case Stage::VisitBakery:
        return L"오렌: 부두에 보낼 빵이야. 밧줄 손질하다 끼니를 놓친 모양이더라고. / 휘: 오늘 건 방패로 쓰기 "
               L"아까워 보이네요. / 오렌: 어제 빵 얘기는 그만하고! 선착장 등불 옆에 놓아 주면 돼.";
    case Stage::ClaimHunt:
        return L"마렌: 길로 나간 사람들이 무사히 돌아왔어. 약속한 열다섯 닢이야. / 휘: 오늘은 저녁을 천천히 "
               L"먹겠네요. / 마렌: 호수에도 들러 봐. 오르벤 영감이 새 목걸이 자랑할 사람을 찾더라.";
    case Stage::MeetFisher:
        return L"오르벤: 아들이 보내 줬어. 이 돌을 달고 있으니 허리가 덜 뻐근하구먼. / 휘: 오늘 고기는 많이 "
               L"잡으셨나요? / 오르벤: 한 마리도! 그래도 여기 앉아 있으니 좋잖나. / 휘: 그건 화도 "
               L"동의하네요. 물에 비친 꼬리를 한참 보고 있습니다.";
    case Stage::PackForRoad:
        return L"로제: 빵도 전달했고 길도 안전해졌네. 운송 품삯 네 닢이야. / 휘: 다음 일은 어디서 구할 수 "
               L"있을까요? / 로제: 서쪽 청파도 항구. 이 소개장을 리네에게 보여 줘. 장신구 가게에서 일손을 "
               L"찾더라. 길에서 먹을 것도 넣어 뒀어.";
    case Stage::MeetJeweler:
        return L"리네: 로제 소개로 오셨군요. 작은 돌 장신구가 잘 팔려서 화물 확인을 못 했어요. / 휘: 피로가 "
               L"풀린다는 그 돌인가요? / 리네: 네. 상처를 고치는 건 아니지만요. 부두 상자의 납품 표식을 "
               L"봐주실래요? 바다 사제 루메도 그 배를 기다리고 있어요.";
    case Stage::HearPortPriest:
        return L"루메: 배가 늦으면 이곳 벤치가 먼저 차요. 다들 누군가를 기다리죠. / 휘: 돌 목걸이를 찬 분이 "
               L"많네요. / 루메: 덜 지치길 바란다며 주는 선물이 됐어요. 테오도 아버지께 하나 드리고 "
               L"싶다더군요. 부두 끝에서 일하는 아이예요.";
    case Stage::FindNextWork:
        return L"테오: 용병이시죠? 항구 길의 마물 둘을 부탁드려도 될까요? 열 닢은 모았어요. / 휘: 선물값까지 "
               L"쓰는 건 아니고? / 테오: 그건 따로 뒀어요. 아버지 목걸이는 꼭 제 돈으로 사고 싶어서요. / 휘: "
               L"그럼 길은 내가 맡지. 여기서 기다려.";
    case Stage::ClaimGift:
        return L"테오: 길이 안전해졌다고 들었어요! 약속한 열 닢이에요. / 휘: 이제 선물 고르러 가겠네. / "
               L"테오: 네. 아버지가 웃으시면 좋겠어요. / 휘: 화, 그건 네 간식이 아니야. 항구 그림부터 그리고 "
               L"가자.";
    case Stage::GetPortPass:
        return L"카이: 납품 표식 확인했소. 품삯 네 닢과 북쪽 길 통행증이오. / 휘: 녹엽으로 가는 길이죠? / "
               L"카이: 그렇소. 수호목 아래에서 약초사 에르나를 찾아보시오. 물레방아에 보낼 짐이 있다더군. "
               L"해안으로 되돌아갈 필요 없이 북쪽 길을 따라가면 되오.";
    case Stage::MeetChild:
        return L"미엘: 화도 그림에 나와? 그럼 나도 그려 줘! 모델료는 도토리 세 개야. / 휘: 내가 내는 거였어? "
               L"/ 미엘: 네 개로 올리기 전에 얼른! 엄마는 저쪽 약초 상자 옆에 있어. / 휘: 먼저 일거리부터 "
               L"여쭙고 올게. 모델님은 잠깐 기다려 주세요.";
    case Stage::HelpHerbalist:
        return L"에르나: 물레방아에 둔 약초 상자를 살펴봐 주실래요? 비가 들었을까 걱정돼서요. 품삯은 미리 "
               L"드릴게요. / 휘: 젖은 자루가 있는지만 보면 될까요? / 에르나: 네. 마른 것은 처마 안으로 넣어 "
               L"주세요. 돌아오는 길에 꽃길도 보세요. 미엘이 가장 좋아하는 곳이에요.";
    case Stage::CheckWarning:
        if (phase < Village::Phase::Warning)
            return L"브란: 아직 길은 열려 있소. 다만 나뭇잎이 이상하다는 신고가 들어와 확인 중이오. / 휘: "
                   L"화도 숲 쪽을 계속 보네요. 여기서 조금 더 살펴보겠습니다.";
        return L"브란: 잎이 말라 가는 게 아니오. 색이 빠진 채 그대로 굳었소. / 휘: 저쪽 집에도 번지고 "
               L"있습니다. / 브란: 주민들을 수호목 쪽으로 모으겠소. 약초사 집에 아이가 남았는지 확인해 "
               L"주시오.";
    case Stage::FindFamily:
        return L"미엘: 엄마가 대답을 안 해. 손도… 차가워. / 휘: …미엘, 내 손 잡자. / 미엘: 엄마는? / 휘: "
               L"다른 사람들이 곁에 있을 거야. 우선 안전한 곳으로 가자. 천천히 걸을게.";
    case Stage::VisitCleric:
        return L"세라: 미엘은 이쪽에 앉혀 주세요. 담요를 가져올게요. / 휘: 에르나는… 이미 완전히 "
               L"탈색됐습니다. / 세라: 그분을 되돌릴 수는 없어요. 그래도 아이 곁에는 있어 줄 수 있죠. / 휘: "
               L"오늘의 숲을 남겨 두겠습니다. 잊지 않도록.";
    case Stage::CompareRecords:
        return L"미엘: 저번 그림엔 꽃이 파랬는데. 엄마도 그 길 좋아했어. / 휘: 엄마가 어떤 표정으로 "
               L"걸으셨는지 기억나? / 미엘: 내가 앞서 뛰면 웃었어. 엄마도 그려 줄 수 있어? / 휘: 그래. 네가 "
               L"이야기해 줘. 듣고 그릴게. / 미엘: 엄마가 좋아한 건 꽃보다, 사실 꽃을 줄 사람을 고르는 "
               L"거였어.";
    case Stage::HearForestKeeper:
        return L"하엘: 미엘은 수련정에서 지내기로 했어요. 오늘은 따뜻한 차부터 먹이려고요. / 휘: 약초 상자는 "
               L"무사했어요. 에르나가 부탁한 일이었습니다. / 하엘: 제가 기억할게요. 돌의 내력을 찾는다면 "
               L"북쪽 아르덴의 엘리안에게 물어보세요. 오래된 기록을 모으는 분이에요.";
    case Stage::MeetScholar:
        return L"엘리안: 작은 돌과 탈색이라… 비슷한 문구를 본 적 있네. / 휘: 누가 만든 재앙인지보다, 지금 "
               L"무슨 일이 일어나는지 알고 싶습니다. / 엘리안: 옛 귀족들은 돌의 흡수를 제한해 회복에 썼지. "
               L"그 제약은 잊히고 효능 이야기만 남았어. 사서 아델라에게 원문을 받아 비교해 보게.";
    case Stage::InspectArchive:
        return L"아델라: 이건 옛 문헌, 옆은 최근 운송 장부예요. 같은 광산 표식이 보이죠? / 휘: 선원과 "
               L"약초사의 집에도 이 돌이 있었어요. / 아델라: 조합 장부와도 맞춰 보세요. 상인 바르크가 "
               L"납품처를 기억할 거예요. 이름을 옮길 종이도 드릴게요.";
    case Stage::TraceTrade:
        return L"바르크: 베르겐의 로한이 찾은 돌이야. 일하고도 덜 지친다니, 가족 몫까지들 샀지. / 휘: 퍼져 "
               L"나간 곳을 확인하고 싶습니다. / 바르크: 조합 앞 화물표에 다 적혀 있어. 이렇게 될 줄 "
               L"알았다면… / 휘: 알고 나서 나눈 선물은 아니었잖습니까. 우선 기록부터 보겠습니다.";
    case Stage::LearnOrigin:
        return L"엘리안: 돌이 흡수한 색이 지하의 본체로 모이는군. 작은 돌이 늘수록 그 속도도 빨라지고. / 휘: "
               L"화가 이 그림에서 떠나질 않네요. / 엘리안: 같은 수정에서 살아 있는 동료가 태어났다는 기록도 "
               L"있네. 본체와 같은 생명은 아니야. / 휘: 어디서 왔든 화는 화죠. 이번 길은 보수 없이 가 "
               L"보겠습니다.";
    case Stage::PrepareCaravan:
        return L"자히르: 베르겐행 짐이 맞네. 확인한 품삯 네 닢이야. / 휘: 광부 로한을 만나러 갑니다. / "
               L"자히르: 북쪽 산길을 넘으면 광석 야적장이 보여. 물과 방한포를 챙기게. 품삯 없는 길에도 밥은 "
               L"필요하니까. / 휘: 그건 화도 꼭 챙기라고 하네요.";
    case Stage::MeetMiner:
        return L"로한: 작은 돌이 가득한 틈을 우연히 찾았어. 허리가 덜 아파서 동료들에게 나눠 줬지. / 휘: "
               L"그보다 깊은 곳으로 가는 길도 있습니까? / 로한: 오래된 갱도로 이어져. 먼저 야적장 표본을 "
               L"보고 가. 치유소의 리다가 일꾼들 상태도 기록해 뒀어.";
    case Stage::VisitMineHealer:
        return L"리다: 덜 지친다는 건 정말이었어요. 그래서 쉬지 않고 일한 분도 많았죠. / 휘: 몸이 괜찮아진 "
               L"줄 알았겠네요. / 리다: 네. 손을 살필게요. 갱도에 가기 전엔 노아에게 검도 맡기세요. "
               L"돌아오시면 다시 봐드릴게요.";
    case Stage::RepairSword:
        return L"노아: 날이 상했네. 지금 손보지 않으면 깊은 데서 부러져. / 휘: 돌아와서 수리비까지 한꺼번에 "
               L"내면… / 노아: 지금 내. 돌아오면 점검은 해 줄 테니까. / 휘: 알겠습니다. 그 전에 이 마을도 한 "
               L"장 남겨 둬야겠네요.";
    case Stage::CollectLamp:
        return L"마르타: 물자 확인한 품삯 네 닢이야. 등불도 받아. 기름은 넉넉히 넣었어. / 휘: 길과 검은 "
               L"준비됐습니다. / 마르타: 그럼 갱도로 가 봐. 돌아올 땐 가게에 들르고. 수프 식기 전에. / 휘: "
               L"화, 이번 일 끝나면 따뜻한 것부터 먹자.";
    default:
        return {};
    }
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
    return FindInspection(stage_) != nullptr;
}
const wchar_t *Quest::InspectionTitle() const
{
    if (const auto *site = FindInspection(stage_))
        return site->title;
    return L"휘의 현장 기록";
}
std::wstring Quest::Inspect(Scene::Position player)
{
    const auto *site = FindInspection(stage_);
    if (!site || Distance(player, TargetPoint()) > InspectionRange)
        return {};
    Profiler::Event("journey_site_inspected", StageKey());
    Advance();
    return site->note;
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
        L"선물로 보였다. 수위표에는 종이 두 번 울리면 광장으로 가라고 적혀 있다.",
        L"배를 타고 세상을 돌고 싶다는 꼬맹이를 만났다. 아버지 목걸이를 살 돈을 모았다. 돌은 피로를 "
        L"덜어줬고, 그 마음은 진짜였다. 진열대엔 다른 가족이 남긴 사연도 가득했다.",
        L"도토리 세 개를 받고 미엘과 화를 그렸다. 미엘은 엄마 같은 약초사가 되고 싶다고 했다. 아직 그림은 "
        L"끝나지 않았다. 대피 게시판에 미엘이 자기 집 대신 꽃을 그려 두었다.",
        L"에르나는 약초를 건네던 자세로 멈췄다. 미엘은 살아 있다. 사람들의 이야기를 그림 곁에 적는다. 수첩이 "
        L"되돌릴 수 있는 것은 없다.",
        L"작은 돌은 색을 본체로 보냈다. 옛 제약은 잊혔고 누구도 재앙을 바라지 않았다. 화도 그 수정에서 "
        L"태어났다. 이 기록은 아직 나만의 것이다.",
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
    if (!check(q.Dialogue(65, Village::Phase::Daily).empty() && q.Dialogue(80, Village::Phase::Daily).empty(),
               "no premature trade or mine revelation"))
        return false;
    q.Talk(88, false, Village::Phase::Daily);
    if (!check(q.Step() == 0, "out-of-order gate"))
        return false;
    q.Talk(0, true, Village::Phase::Daily);
    if (!check(q.Step() == 0, "frozen interaction"))
        return false;
    int kills = 10, sitesInspected = 0;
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
            const auto location = q.TargetPoint();
            if (!check(!q.Inspect(location).empty() && q.Current() != before && q.Inspect(location).empty(),
                       "inspection advances once"))
                return false;
            ++sitesInspected;
        }
        else if (q.TargetNpc() >= 0)
        {
            if (!check(!q.Dialogue(q.TargetNpc(), q.RequiredPhase()).empty(),
                       "active NPC has story dialogue"))
                return false;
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
    if (!check(sitesInspected == 10, "all five regions have two physical investigations"))
        return false;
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
