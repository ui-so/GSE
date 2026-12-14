#include "RegionalLife.h"
#include <algorithm>
#include <cmath>
#include <set>
namespace RegionalLife
{
namespace
{
using Words = std::array<const wchar_t *, 20>;
const Words names[5] = {
    {L"마렌", L"오렌", L"노엘", L"오르벤", L"토린", L"로제", L"에바", L"벨",   L"켈란", L"이리스",
     L"도란", L"세나", L"밀로", L"아델",   L"가온", L"로웬", L"세라", L"로나", L"루카", L"핀"},
    {L"네리", L"로렌", L"에릭", L"이안", L"카이", L"리네", L"모아", L"마리스", L"데릭", L"타나",
     L"브램", L"실라", L"린트", L"소피", L"유안", L"세드", L"루메", L"소라",   L"테오", L"레온"},
    {L"하엘", L"모린", L"리프", L"네아", L"오스", L"루엘", L"소이", L"아린",   L"루크", L"베라",
     L"소란", L"실비", L"아몬", L"루나", L"나린", L"엘로", L"에덴", L"에르나", L"미엘", L"로안"},
    {L"엘리안", L"하룬", L"다린", L"카림",   L"자히르", L"바르크", L"아샤", L"미르", L"타렉", L"릴라",
     L"바실",   L"누라", L"사린", L"아델라", L"라힘",   L"세피",   L"하나", L"모렌", L"레야", L"키란"},
    {L"로한", L"엘사",   L"보르", L"실렌",   L"울프", L"마르타", L"이보", L"루네", L"노아", L"다그",
     L"테른", L"프리다", L"오토", L"이네스", L"에곤", L"헤르",   L"리다", L"모나", L"닐스", L"카야"}};
const Words roles[5] = {
    {L"여관 주인",   L"제빵사",   L"물지기", L"어부", L"문지기",    L"잡화상", L"농부의 아이",
     L"종지기",      L"대장장이", L"정원사", L"목수", L"재봉사",    L"양봉가", L"수습 사제",
     L"호수 길잡이", L"행상",     L"성직자", L"농부", L"견습 화가", L"숲지기"},
    {L"여관 주인",     L"항구 제빵사", L"하역 인부",   L"선장",        L"세관 경비",
     L"장신구 제작자", L"배 심부름꾼", L"등대지기",    L"선박 수리공", L"그물 수선사",
     L"밧줄 장인",     L"돛 재봉사",   L"소금 상인",   L"치유사",      L"해안 길잡이",
     L"선단 행상",     L"바다 사제",   L"진주 채집인", L"견습 선원",   L"부두 경비"},
    {L"수련정 주인",   L"열매 제빵사",   L"제분소 일꾼", L"약초 채집가", L"숲 파수꾼",
     L"소환구 장인",   L"도토리 수집가", L"수호목지기",  L"목공 장인",   L"꽃지기",
     L"물레방아 장인", L"염색 장인",     L"버섯 농부",   L"수호 수습생", L"숲 길잡이",
     L"씨앗 행상",     L"돌봄 담당자",   L"약초사",      L"그림 모델",   L"숲지기"},
    {L"고문헌 수집가", L"향신료 제빵사", L"마구간 일꾼", L"수로지기",    L"관문 경비",
     L"상인",          L"심부름꾼",      L"별 관측자",   L"대장장이",    L"오아시스 정원사",
     L"마차 수리공",   L"천막 장인",     L"향료상",      L"기록관 사서", L"협곡 길잡이",
     L"대상단 상인",   L"여행자 돌봄인", L"가죽 장인",   L"기록관 수습", L"협곡 감시병"},
    {L"광부",        L"여관 제빵사",     L"광석 운반공", L"야적장 감독", L"산길 경비",
     L"보급 상인",   L"작업장 심부름꾼", L"갱도 종지기", L"대장장이",    L"제설 담당",
     L"궤도 수리공", L"방한복 장인",     L"제련공",      L"치유소 조수", L"산길 길잡이",
     L"광석 행상",   L"성소 돌봄인",     L"선광 노동자", L"견습 광부",   L"광산 파수꾼"}};
const Words specifics[5] = {{L"호수 쪽 방은 싸지만 화가 창문으로 물고기를 세면 잠을 못 자겠네.",
                             L"오늘 빵은 방패보다 부드러워. 어제 것은 묻지 말고.",
                             L"호수 물을 그대로 마시지 말고 우물로 와요.",
                             L"배는 부두에 묶고 낚시는 마음을 풀어 놓고 하는 거지.",
                             L"서문은 채집꾼, 남문은 여행객. 둘 다 진흙 발자국은 똑같아.",
                             L"낚싯줄과 붕대를 헷갈려 사 가는 용병이 의외로 많아요.",
                             L"풍차가 멈추면 바람을 부르려고 손뼉을 쳐요.",
                             L"성소 종은 아침 식사 시간도 알려 주지요.",
                             L"호미도 고치고 검도 고쳐. 요즘은 호미가 더 바빠.",
                             L"성소 계단의 꽃은 꺾지 말고 그려 주겠어요?",
                             L"선착장 나무는 젖어도 발이 미끄러지지 않게 다듬어야 해.",
                             L"망토 끝이 헤졌군요. 여행자의 지도는 옷자락에도 남네요.",
                             L"벌은 금빛을 좋아해. 그 망토 장식도 조심하라고.",
                             L"기도가 끝나면 농장에 물을 나르러 가요.",
                             L"호수에서 항구까지 가는 길은 중앙 광장에서 이어집니다.",
                             L"내 장부보다 먼저 닳는 건 신발 밑창이야.",
                             L"치료는 살아 있는 이의 손을 놓지 않는 일이에요.",
                             L"밀이 여물면 마을 전체가 빵 냄새로 가득해져.",
                             L"화의 꼬리를 그리다 종이가 먼저 모자랐어요.",
                             L"북쪽 숲에선 이끼가 없는 돌을 디디는 게 낫지."},
                            {L"파도 소리가 시끄럽다고? 조용한 방은 배가 없는 날에만 있어.",
                             L"선원용 빵은 짭짤해야 해. 바닷바람 때문만은 아니지.",
                             L"상자를 셋 옮겼는데 장부엔 둘이야. 내 허리만 정확하군.",
                             L"바람이 돌아서면 닻부터 살펴. 바다에 성급한 사람 자리는 없어.",
                             L"물건은 신고하고 농담은 그냥 통과하시오.",
                             L"작은 돌 장신구는 은장식에 달면 더욱 맑게 보여요.",
                             L"닻 매듭을 풀기 전에 선장님 허락부터 받아야 해요.",
                             L"등대 불빛은 멀리 떠난 사람에게 보내는 인사야.",
                             L"판자 한 장을 아끼면 배 한 척이 물을 더 먹게 돼.",
                             L"그물 구멍은 작아도 빠져나간 물고기는 항상 크다니까.",
                             L"밧줄을 꼬는 동안 내 걱정도 같이 꼬였어.",
                             L"돛은 넓지만 바늘은 하나야. 서두르지 말고 기다려요.",
                             L"소금은 젖으면 곤란해. 바다 옆 가게치곤 힘든 장사지.",
                             L"배 멀미 약은 승선 전에 드세요. 용감함과는 관계없어요.",
                             L"숲길로 가면 짐이 젖지 않지만 구두는 진흙투성이가 돼요.",
                             L"오늘 온 배의 소식은 광장에 들러 직접 전할 참이야.",
                             L"돌아올 이를 기다리는 기도도 항해만큼 오래 걸려요.",
                             L"조개 속 진주는 기다린 시간만큼 자라는 걸까요?",
                             L"아버지 목걸이를 사고 싶어요. 제 품삯으로요.",
                             L"해 질 무렵 부두 판자가 젖으니 뛰지 마시오."},
                            {L"수련정에서는 새소리보다 먼저 차 주전자가 울어요.",
                             L"열매빵은 오늘 딴 열매로만 구워요. 새에게도 남겨 두죠.",
                             L"물레방아가 쉬면 밀가루 자루도 잠시 쉬어야 해.",
                             L"같은 잎도 그늘에서 자란 것은 향이 달라요.",
                             L"이 숲의 징후는 익숙해도 방심해선 안 돼.",
                             L"소환구는 친구를 가두는 상자가 아니라 인사를 건네는 도구예요.",
                             L"도토리는 모두 주머니에 넣으면 숲이 배고파져요.",
                             L"수호목 곁에 앉으면 오늘 한 말이 조금 또렷이 들려요.",
                             L"나이테를 거스르면 나무도 연장도 고집을 부려.",
                             L"꽃을 옮길 땐 흙도 같이 옮겨야 덜 외로워요.",
                             L"물레바퀴 소리가 고르면 오늘 밀가루도 곱지.",
                             L"이 초록은 잎이 아니라 껍질로 물들였어요.",
                             L"먹을 수 없는 버섯도 숲에서는 제 할 일이 있어.",
                             L"수호 의식보다 먼저 배워야 할 건 길 잃은 이 돕기래요.",
                             L"나뭇가지 표시는 꺾인 방향보다 묶인 끈 색을 보세요.",
                             L"남쪽 마을에 가져갈 씨앗은 발아한 것부터 세지 않아요.",
                             L"뜨거운 차를 준비했어요. 말하고 싶을 때까지 곁에 있을게요.",
                             L"약초만큼 중요한 건 곁에서 쉬게 해 주는 손이에요.",
                             L"내가 가만히 있을 테니 화도 가만히 있어야 해!",
                             L"깊은 숲의 동굴 앞에서는 횃불을 꺼뜨리지 마."},
                            {L"문헌의 얼룩도 기록이지. 차를 엎질렀다는 기록이지만.",
                             L"협곡 빵엔 향료를 조금만 넣어. 값은 조금이 아니거든.",
                             L"말에게 먼저 물을 주면 여행자도 마음을 놓지요.",
                             L"이 수로는 먼 산의 눈 녹은 물을 나릅니다.",
                             L"북문은 산길, 남문은 사막. 잘못 들면 모래가 먼저 알려 주지.",
                             L"베르겐의 돌은 싸고 가벼워서 짐칸마다 담겼지.",
                             L"장부는 가벼운데 심부름 길은 왜 이렇게 길까요?",
                             L"협곡 위 하늘은 좁아도 별은 모자라지 않아요.",
                             L"모래 낀 칼집은 검보다 주인을 더 괴롭혀.",
                             L"그늘 한 뼘에 목숨 여럿이 기대는 곳이지요.",
                             L"바퀴는 둥글어도 모든 길이 순탄하진 않아.",
                             L"천막은 바람을 이기는 대신 흘려보내야 오래가요.",
                             L"향신료는 섞기 전에 이름부터 기억하세요.",
                             L"귀족들의 옛 문헌은 안쪽 서가에 있어요.",
                             L"돌다리의 낮은 쪽을 따라가면 북쪽 길로 이어져요.",
                             L"흥정은 끝났어도 소식 교환은 이제 시작이지.",
                             L"마른 입술에 설교보다 물 한 잔이 먼저겠지요.",
                             L"가죽은 그늘에서 말려야 오래 버텨요.",
                             L"베껴 쓴 글자가 꿈에서도 줄을 맞추고 있어요.",
                             L"절벽의 바람은 갑자기 방향을 바꾸니 망토를 여미시오."},
                            {L"광산에서 찾은 작은 돌 덕분에 허리가 덜 고돼졌지.",
                             L"추운 날의 빵은 식기 전에 나누는 게 일이에요.",
                             L"광석 수레는 내리막에서 더 무거워진다니까.",
                             L"광석을 섞어 쌓으면 제련공의 눈썹이 먼저 녹아 버려.",
                             L"동쪽 길은 오래된 채굴장으로 이어져. 눈이 깊으니 조심해.",
                             L"붕대와 장갑은 두 벌씩 사요. 젖은 것은 추위를 못 막거든.",
                             L"석탄 자루를 들면 내 코도 굴뚝처럼 까매져요.",
                             L"갱도 종 세 번이면 모두 손을 멈추고 귀를 기울여.",
                             L"돌아오면 검 상태를 다시 봐줄게. 수리비는 지금 내고.",
                             L"눈을 치우면 뒤에서 또 내려. 하늘도 일꾼이 필요해.",
                             L"레일 틈이 벌어지기 전에 쐐기를 박아야 해.",
                             L"망토 안감은 멋보다 바람이 안 드는 게 먼저예요.",
                             L"용광로 앞은 더워도 밖에 나갈 땐 장갑을 챙겨.",
                             L"손끝 감각이 없으면 참지 말고 치유소로 오세요.",
                             L"깃발에서 다음 깃발이 안 보이면 눈보라가 오는 거예요.",
                             L"산 아래 시장의 소식은 제가 걸어서 가져왔어요.",
                             L"성소의 초는 돌아올 이의 자리에도 하나 남겨요.",
                             L"빛나는 돌은 선별대에 따로 모으라고 했어요.",
                             L"첫 곡괭이는 무겁지만 첫 품삯은 이상하게 가벼워요.",
                             L"허가받지 않은 갱도는 광부도 혼자 들어가지 않아."}};
const wchar_t *contexts[] = {
    L"호수와 농장이 마을의 하루를 먹여 살려요.", L"파도와 선박의 출입에 맞춰 이곳의 하루가 바뀌지요.",
    L"수호목과 물레방아가 우리 생활의 중심이에요.", L"이 협곡에서는 장부와 물 한 잔이 모두 귀하답니다.",
    L"광산과 제련소가 멈추면 마을의 저녁도 추워져요."};
// Follow-up visits reflect the resident's work rather than repeating a biography.
const wchar_t *followups[9][2] = {
    {L"자리 하나 비워 뒀어요. 짐부터 내려놓으세요.",
     L"뜨거운 음식은 서두르지 않고 먹는 게 제일이에요. 화 몫도 조금 덜어 둘게요."},
    {L"손질이 거의 끝났어요. 조금만 기다리면 마무리할 수 있겠네요.",
     L"쓰다 망가진 건 부끄러운 게 아니에요. 고칠 수 있을 때 가져오세요."},
    {L"살 물건이 없으면 구경만 하셔도 돼요. 여행 얘기라면 저도 좋아해요.",
     L"짐을 너무 늘리진 마세요. 길에서는 동전보다 가벼운 배낭이 고마울 때도 있죠."},
    {L"순찰이 끝나면 길 상태를 다시 살펴볼 참이오. 낯선 흔적을 보면 알려 주시오.",
     L"혼자 앞서가지 마시오. 동료가 따라오는지도 가끔 돌아보고."},
    {L"오늘 필요한 만큼은 모았어요. 남은 건 다음 사람과 짐승들 몫이죠.",
     L"이 흙냄새가 나면 집에 온 것 같아요. 오래 떠나 있던 날엔 더 그렇고요."},
    {L"화도 같이 놀면 안 돼? 꼬리는 안 잡을게. 약속!",
     L"다음에 오면 길에서 본 걸 이야기해 줘. 무서운 건 조금만 빼고."},
    {L"잠깐 앉았다 가요. 이야기하지 않아도 괜찮으니까.",
     L"누군가 기억해 주면 평범한 하루도 오래 남겠죠. 당신 수첩처럼요."},
    {L"이번 짐만 옮기면 허리를 펴겠어요. 그 말 벌써 세 번째네요.",
     L"매듭을 다시 묶었으니 이제 괜찮아요. 덜컹거리는 짐은 길에서 더 무거워지더군요."},
    {L"다음 마을에 전할 소식을 정리하고 있어요. 직접 다녀와야 확실하니까요.",
     L"먼저 출발할게요. 소식도 신발이 있어야 멀리 가더라고요."}};
const wchar_t *temperaments[] = {L"차분한", L"수다스러운", L"꼼꼼한", L"낙천적인", L"신중한"};
const Routine routines[] = {Routine::Host,    Routine::Craft,   Routine::Carry,   Routine::Reflect,
                            Routine::Patrol,  Routine::Vendor,  Routine::Play,    Routine::Reflect,
                            Routine::Craft,   Routine::Gather,  Routine::Carry,   Routine::Craft,
                            Routine::Gather,  Routine::Reflect, Routine::Courier, Routine::Courier,
                            Routine::Reflect, Routine::Gather,  Routine::Play,    Routine::Patrol};
} // namespace
const Resident &Get(int village, int local)
{
    static const auto residents = [] {
        std::array<Resident, 100> values{};
        for (int v = 0; v < 5; ++v)
            for (int i = 0; i < 20; ++i)
            {
                auto &r = values[size_t(v * 20 + i)];
                r.name = names[v][i];
                r.role = roles[v][i];
                r.routine = routines[i];
                r.speed = .72f + float((i * 7 + v * 3) % 11) * .085f;
                if (r.routine == Routine::Play)
                    r.speed = 1.7f;
                if (r.routine == Routine::Patrol)
                    r.speed = 1.35f;
                r.patience = 2 + float((i * 13 + v * 7) % 17);
                switch (r.routine)
                {
                case Routine::Host:
                    r.appearance = 1;
                    break;
                case Routine::Craft:
                    r.appearance = 2;
                    break;
                case Routine::Vendor:
                case Routine::Carry:
                case Routine::Courier:
                    r.appearance = 3;
                    break;
                case Routine::Patrol:
                    r.appearance = 5;
                    break;
                case Routine::Gather:
                    r.appearance = 6;
                    break;
                case Routine::Play:
                    r.appearance = 7;
                    break;
                default:
                    r.appearance = 8;
                    break;
                }
                if (i == 3 || (v == 4 && (i == 0 || i == 2)))
                    r.appearance = 4;
                if (v == 3 && (i == 0 || i == 13 || i == 18))
                    r.appearance = 8;
                r.biography = std::wstring(temperaments[(v + i) % 5]) + L" " + r.role + L" · " +
                              WorldLayout::Settlements()[v].name;
                r.lines = {specifics[v][i], std::wstring(contexts[v]) + L" / " + followups[int(r.routine)][0],
                           followups[int(r.routine)][1]};
            }
        return values;
    }();
    return residents.at(size_t(std::clamp(village, 0, 4) * 20 + std::clamp(local, 0, 19)));
}
Scene::Position Destination(int village, int local, Scene::Position home, int visit)
{
    const auto &r = Get(village, local);
    int step = (visit + local + village) % 4;
    auto plaza = WorldLayout::Plaza(village);
    constexpr Scene::Position patrol[] = {{-4, -1}, {4, -1}, {4, 3}, {-4, 3}};
    constexpr Scene::Position play[] = {{0, 0}, {2.5f, .5f}, {1, 3}, {-1.5f, 1}};
    switch (r.routine)
    {
    case Routine::Patrol:
        return {plaza.x + patrol[step].x, plaza.y + patrol[step].y};
    case Routine::Vendor:
    case Routine::Carry:
        if (step == 1 || step == 2)
            return {plaza.x + float(local % 3 - 1) * 2, plaza.y + float(local % 2) * 2};
        return home;
    case Routine::Play:
        return {home.x + play[step].x, home.y + play[step].y};
    case Routine::Gather:
        return {home.x + std::cos(float(visit) * 1.7f + local) * 2.5f,
                home.y + std::sin(float(visit) * 1.7f + local) * 2.5f};
    case Routine::Craft:
        return {home.x + (step % 2 ? .65f : 0), home.y + (step % 2 ? .3f : 0)};
    case Routine::Reflect:
        return step == 2 ? Scene::Position{home.x - 1, home.y + .6f} : home;
    default:
        return home;
    }
}
const wchar_t *Activity(Routine routine, bool walking)
{
    static const wchar_t *idle[] = {L"손님 맞이",     L"작업 · 손질",   L"장터 흥정",
                                    L"경계 · 망보기", L"채집 · 돌보기", L"놀이 · 호기심",
                                    L"기록 · 휴식",   L"화물 정리",     L"소식 교환"};
    static const wchar_t *move[] = {L"손님에게 이동", L"작업대 오가기", L"장터 방문",
                                    L"광장 순찰",     L"채집지 살피기", L"친구 곁 달리기",
                                    L"산책 · 관찰",   L"물자 운반",     L"소문 운반"};
    return (walking ? move : idle)[int(routine)];
}
bool RunTests(std::string &report)
{
    std::set<std::wstring> unique;
    std::set<int> kinds;
    float slow = 2, fast = 0;
    for (int v = 0; v < 5; ++v)
        for (int i = 0; i < 20; ++i)
        {
            const auto &r = Get(v, i);
            unique.insert(r.lines[0]);
            kinds.insert(int(r.routine));
            slow = std::min(slow, r.speed);
            fast = std::max(fast, r.speed);
            if (r.name.empty() || r.role.empty() || r.lines[2].empty())
                return false;
        }
    const bool storyOutfits = Get(0, 0).appearance == 1 && Get(1, 5).appearance == 3 &&
                              Get(2, 18).appearance == 7 && Get(3, 0).appearance == 8 &&
                              Get(4, 0).appearance == 4;
    bool okay = unique.size() == 100 && kinds.size() == 9 && fast - slow > .8f && storyOutfits;
    report +=
        okay
            ? "PASS: 100 regional biographies and unique first lines, nine routines, varied walking speeds.\n"
            : "FAIL: regional resident diversity.\n";
    return okay;
}
} // namespace RegionalLife
