"""Жоба бойынша есеп (қазақша) — Word (.docx). Безендіру көмекшілері report.py-дан алынады."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
lines = open(os.path.join(HERE, "report.py"), encoding="utf-8-sig").read().split("\n")
end = next(i for i, l in enumerate(lines) if l.startswith("def pattern("))
helpers = "\n".join(lines[:end])
helpers = helpers.replace("Рисунок", "Сурет").replace('os.path.join(ROOT, "uml")', 'os.path.join(ROOT, "uml_kz")')
ns = {"__file__": os.path.join(HERE, "report.py"), "__name__": "report_kz"}
exec(compile(helpers, "report_helpers", "exec"), ns)
globals().update({k: v for k, v in ns.items() if not k.startswith("__")})

OUT = os.path.join(ROOT, "Есеп_Sora_no_Sekai_KZ.docx")


def pattern(num, name, kz, uml, idea, where, listing, listing_title, why, demo):
    doc.add_heading(f"3.{num} {name} ({kz})", 2)
    rich([("Үлгінің мәні. ", True), (idea, False)])
    rich([("Ойындағы қолданылуы. ", True), (where, False)])
    image(os.path.join(UML, uml), f"{name} үлгісінің UML-диаграммасы")
    code(listing, listing_title)
    rich([("Неге дәл осы жерде. ", True), (why, False)])
    rich([("Ойында қалай көруге болады. ", True), (demo, False)])


# ============================== ТИТУЛ ==============================
p("Қазақстан Республикасы Ғылым және жоғары білім министрлігі", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("_______________________________________________", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("(университеттің атауы)", italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=10, indent=False)
for _ in range(5):
    doc.add_paragraph()
p("ЖОБА БОЙЫНША ЕСЕП", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=20, indent=False)
p("«Жобалау үлгілері» пәні бойынша", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
doc.add_paragraph()
p("Тақырыбы: «Рөлдік ойын қозғалтқышы (RPG game engine)»", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=15, indent=False)
p("СОРА НО СЭКАЙ: Жарылған аспан — Unreal Engine 5.8 (C++) негізіндегі экшен-RPG", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("Үлгілер: Singleton, Facade, Command, State, Strategy, Observer, Abstract Factory, Prototype, Bridge",
  italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=11.5, indent=False)
for _ in range(6):
    doc.add_paragraph()
p("Орындаған: ______________________", align=WD_ALIGN_PARAGRAPH.RIGHT, indent=False)
p("Тексерген: ______________________", align=WD_ALIGN_PARAGRAPH.RIGHT, indent=False)
for _ in range(4):
    doc.add_paragraph()
p("Алматы, 2026", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
page_break()

# ============================== МАЗМҰНЫ ==============================
doc.add_heading("Мазмұны", 1)
for line in ["Кіріспе", "1. Ойынның сипаттамасы", "2. Архитектура және технологиялар", "3. Жобалау үлгілері (9)",
             "   3.1 Singleton   3.2 Facade   3.3 Command", "   3.4 State   3.5 Strategy   3.6 Observer",
             "   3.7 Abstract Factory   3.8 Prototype   3.9 Bridge", "4. Үлгілер бірге қалай жұмыс істейді",
             "5. Тестілеу", "Қорытынды", "А қосымшасы. Үлгілерді кодтан қайдан табуға болады", "Б қосымшасы. Басқару"]:
    p(line, indent=False)
page_break()

# ============================== КІРІСПЕ ==============================
doc.add_heading("Кіріспе", 1)
p("Жобаның мақсаты — RPG жанрындағы ойын қозғалтқышын және соның негізінде толыққанды ойын жасау. "
  "Ойынның архитектурасы тоғыз классикалық жобалау үлгісіне құрылған. Үлгілер «көрсету үшін» емес, "
  "әрқайсысы ойындағы нақты бір мәселені шешеді: пернені басудан бастап аралға арналған жауларды таңдауға дейін.")
p("«Сора но Сэкай: Жарылған аспан» (空の世界 — «аспан әлемі») ойыны Unreal Engine 5.8 қозғалтқышында C++ тілінде жазылған. "
  "Бұл үшінші тұлғадан көрсетілетін экшен-RPG: комбо мен жалтаруы бар шайқас, деңгей көтеру, дағдылар, "
  "сиректігі әртүрлі жабдықтар, квесттер, диалогтар, екі фазалы бас жау, сақтау және басты экран.")
rich([("Жобаның міндеттері: ", True), ("1) модульдік архитектураны жобалау; 2) 9 үлгіні нақты ойын механикаларында іске асыру; "
       "3) ойынды автоматты түрде тексеруді қамтамасыз ету; 4) UML-диаграммалар мен құжаттаманы дайындау.", False)])

# ============================== 1. ОЙЫН ==============================
doc.add_heading("1. Ойынның сипаттамасы", 1)
doc.add_heading("1.1 Сюжет және әлем", 2)
p("Сора әлемі — бұлттар тұңғиығының үстінде қалқып жүрген аралдар. Жүз жыл бұрын аспан жарылып, "
  "жарықтардан (Хибики) Кагэ көлеңкелері шыға бастады. Кайто Амэмия — Аспан ғибадатханасынан қуылған күзетші, "
  "өйткені оның Кураимэ қылышы жаулардың қараңғылығын сіңіреді. Дәл осы тыйым салынған күш қана жарықтарды жаба алады.")
image(os.path.join(SHOTS, "01_title.png"), "Басты экран: Кадзэмура аралының көрінісі", 15)
image(os.path.join(SHOTS, "04_wave.png"), "Кагэ толқынымен және Кагэ-самураймен шайқас", 15)
doc.add_heading("1.2 Ойын барысы", 2)
bullets([
    "Шайқас: үш соққылы комбо, ауыр соққы, осалсыз кадрлары бар жалтару, нысананы ұстау, тигенде сәтке тоқтау.",
    "Дағдылар: 1–4 пернелеріндегі 4 белсенді дағды және соққыдан толатын «Сіңіру» шкаласы.",
    "RPG: деңгейлер мен тәжірибе, сипаттамалар (Күш, Ептілік, Рух), дағды ұпайлары, дағды дәрежелері.",
    "Жабдық: қару, сауыт, тұмар; жаулардан төрт сиректіктегі олжа түседі.",
    "Арал сюжеті: ақсақал Сайго → Кагэ толқыны → Аспан жарығы → Цукиёми-но Кагэ бас жауы (2 фаза).",
    "Сақтау: жаңа деңгейде және тапсырма ауысқанда автосақтау, «Жаңа ойын / Жалғастыру» басты экраны.",
    "Үзіліс мәзірі: графика сапасы (Төмен…Ультра), дыбыс деңгейі, FPS есептегіші, басты мәзірге шығу.",
    "Диалогтар: мәтін әріппен басылады, камера сөйлесушіге жақындайды, кейіпкерлердің портреттері.",
    "Дыбыс: кодпен синтезделген эффектілер, жел, тыныш және шайқас музыкасы, олар бірқалыпты ауысады.",
    "Әлем: Кадзэмура аралы тегін CC0-модельдерден (Quaternius) жасалған — сакуралар, шөп, тории, базар, ауадағы жапырақтар.",
])
image(os.path.join(SHOTS, "03_dialogue.png"), "Ақсақал Сайгомен манхва стиліндегі диалог", 15)
image(os.path.join(SHOTS, "06_boss_phase2.png"), "Бас жаумен шайқас", 15)
image(os.path.join(SHOTS, "10_menu.png"), "Кейіпкер мәзірі: сипаттамалар, жабдық, дағдылар", 15)

# ============================== 2. АРХИТЕКТУРА ==============================
doc.add_heading("2. Архитектура және технологиялар", 1)
table([
    ["Құрамдас", "Шешім"],
    ["Қозғалтқыш", "Unreal Engine 5.8.4, Lumen жарығы, көлемді бұлттар, тұман"],
    ["Тіл", "C++ (бүкіл ойын логикасы), Python (деңгей мен материалдарды редакторда құрастыру)"],
    ["Анимация", "өзіндік C++ анимация графы (FAnimInstanceProxy): тыныштық/қадам/жүгіру араластыру + әрекеттер қабаты"],
    ["Графика", "аниме стиліндегі пост-эффект (контурлар + мультфильмдік көлеңкелер), HLSL тілінде жазылған"],
    ["Интерфейс", "Canvas-тағы HUD: қиғаш жолақтар, диалогтар, мәзір, басты экран — виджет ассеттерінсіз"],
    ["Ассеттер", "Mixamo кейіпкері мен 49 анимация; Quaternius табиғаты мен реквизиті (CC0); дыбыс пен музыка кодпен синтезделген"],
    ["Жинақ", "бөлек SoraNoSekai.exe ойыны (Shipping), Unreal-сыз іске қосылады"],
], widths=[3.5, 13])
p("Код модульдерге бөлінген: Characters, Components, Combat, Skills, Items, Input, AI, World, Quests, UI, Core, "
  "Animation, FX. Модульдер оқиғалар (Observer), фасад және фабрикалар арқылы байланысады, сондықтан оларды бір-біріне тәуелсіз өзгертуге болады.")
image(os.path.join(UML, "00_architecture.png"), "Жобаның архитектурасы", 16.5)

# ============================== 3. ҮЛГІЛЕР ==============================
doc.add_heading("3. Жобалау үлгілері", 1)
p("Әр үлгі үшін төменде: оның мәні, ойында қайда қолданылғаны, UML-диаграмма, нақты кодтан үзінді, "
  "неге дәл осы жерде қажет екені және ойын барысында оны қалай көруге болатыны берілген.")

pattern(1, "Singleton", "Жалғыз нұсқа", "01_singleton.png",
        "кластың тек бір данасы болатынына кепілдік береді және оған жаһандық қол жеткізу нүктесін ұсынады.",
        "FSoraItemDatabase заттар базасы — жабық конструкторы мен статикалық Get() әдісі бар классикалық жалғыз нұсқа; "
        "USoraQuestSubsystem сюжет менеджері — ойын әлеміне біреу ғана, оны қозғалтқыштың өзі жасайды, қол жеткізу Get(world) арқылы.",
        """
class FSoraItemDatabase
{
public:
    static const FSoraItemDatabase& Get()
    {
        static FSoraItemDatabase Instance;   // бір рет жасалады
        return Instance;
    }
    FSoraItem Clone(FName Id) const;
private:
    FSoraItemDatabase();                     // сырттан жасауға болмайды
    TMap<FName, FSoraItem> Prototypes;
};

// кез келген жерде:  FSoraItemDatabase::Get().RollDrop(EnemyLevel);""", "1-листинг — Items/SoraItem.h",
        "заттар кестесі мен сюжет күйі бүкіл ойын үшін бірыңғай болуы керек: базаның немесе квест менеджерінің "
        "екі көшірмесі сәйкессіздікке әкелер еді (жау біреуінде есептеліп, тапсырма екіншісінде тұрып қалады).",
        "жауды өлтіргенде жоғарғы оң бұрыштағы «Кагэ-ны қуу (3/5)» есептегіші өседі; олжа әрқашан бір базадан алынады.")

pattern(2, "Facade", "Фасад", "02_facade.png",
        "күрделі ішкі жүйелер тобына қарапайым бірыңғай интерфейс береді.",
        "USoraGameFacade — сегіз қарапайым әдіс (NewGame, ContinueGame, SaveGame, HasSave, GetObjectiveText…). "
        "Басты экран, HUD және кейіпкер тек фасадқа жүгінеді, ал фасадтың өзі сақтау, квесттер, жау фабрикалары "
        "және HUD баннерлерімен жұмыс істейді.",
        """
void USoraGameFacade::NewGame(ASoraPlayerCharacter* Hero)
{
    USoraSaveGame::Delete();
    USoraQuestSubsystem::Get(this)->SetStep(0);
    ShowBanner(GetIslandName().ToUpper(), TEXT("Остров Ветров"));
}

// басты экран:
case 0: Game->NewGame(this); break;
case 1: Game->ContinueGame(this); break;
default: Game->QuitGame(); break;""", "2-листинг — Core/SoraGameFacade.cpp",
        "мәзір сақтау ұяшықтары мен квест қадамдарының қалай құрылғанын білмеуі тиіс. Сақтау пішімін өзгертсек, "
        "мәзір мен HUD өзгермейді.",
        "басты экран: «Жаңа ойын», «Жалғастыру» (сақтау болса ғана белсенді), «Шығу».")

pattern(3, "Command", "Команда", "03_command.png",
        "сұранысты (әрекетті) объектіге айналдырады: оны беруге, кейінге қалдыруға, тарихқа сақтауға болады.",
        "ойыншының әр әрекеті — USoraCommand объектісі (соққы, ауыр соққы, жалтару, дағды, сөйлесу, емдеу). "
        "Перне тек «қай команданы іске қосу керегін» біледі. Шақырушы тарихты және енгізу буферін жүргізеді: "
        "кейіпкер жалтарып жатқанда басылған соққы жалтару біткен бойда өзі орындалады (0,3 с терезе).",
        """
void USoraCommandInvoker::Run(USoraCommand* Command, ASoraPlayerCharacter* Hero, float Now)
{
    if (Command->Execute(Hero))
        History.Add(Command->GetName());
    else if (Command->IsBufferable())
    {
        Buffered = Command;      // кейіпкер босағанда қайталаймыз
        BufferedAt = Now;
    }
}

bool USoraCommand_Dodge::Execute(ASoraPlayerCharacter* Hero) { return Hero->Dodge(); }""",
        "3-листинг — Input/SoraCommand.cpp",
        "енгізу буфері — экшен-ойындардың стандарты: онсыз «сәл ертерек» басылған перне жай ғана жоғалып кетеді. "
        "Сонымен қатар командалар пернетақта мен геймпад орналасуын кейіпкер логикасынан бөледі.",
        "жалтару (Alt) кезінде ТСБ басыңыз — соққы жалтарудан кейін бірден орындалады.")

pattern(4, "State", "Күй", "04_state.png",
        "ішкі күй өзгергенде объектінің мінез-құлқын өзгертуге мүмкіндік береді; әр күй — жеке класс.",
        "жау ЖИ-і: Enter / Tick / Exit әдістері бар Idle, Chase, Attack, Stagger, Dead кластары. Жау күйлер кестесін "
        "сақтайды, ал Tick-те тек ағымдағы күйді шақырады. Өтулерді күйлердің өздері шешеді.",
        """
void ASoraEnemyCharacter::SetState(ESoraEnemyState NewState)
{
    if (USoraEnemyState* Old = CurrentState()) Old->Exit(this);
    State = NewState;
    if (USoraEnemyState* New = CurrentState()) New->Enter(this);
}

void USoraEnemyState_Stagger::Enter(ASoraEnemyCharacter* E)
{
    E->GetCombat()->Interrupt();        // сермеуді тоқтату
    E->PlayAnim(TEXT("Hit"), E->StaggerTime);
}""", "4-листинг — AI/SoraEnemyState.cpp",
        "бір үлкен switch орнына әр мінез-құлық өз класында тұр; жаңа күй (мысалы, «шегіну») қалғандарын өзгертпей қосылады.",
        "соққылар сериясы жаудың тұрысын бұзады — ол селт етіп (Stagger), жарты секундқа шабуылын тоқтатады.")

pattern(5, "Strategy", "Стратегия", "09_strategy.png",
        "бір-бірін алмастыра алатын алгоритмдер жиынын анықтайды және оларды жұмыс кезінде таңдауға мүмкіндік береді.",
        "кейіпкердің дағдылары: Execute() әдісі бар USoraSkill; нақты стратегиялар — Кадзэ-гири (серпіліс), Цумудзи (құйын), "
        "Кюсю (емдеу және күшейту), Кагэ-но Хоко (қараңғылық жарылысы). Дағдылар компоненті кулдаунды, төзімділікті және "
        "Сіңіру шкаласын тексеріп, ұяшықтағы стратегияның Execute() әдісін шақырады.",
        """
bool USoraSkillComponent::TryActivate(int32 Slot)
{
    USoraSkill* Skill = GetSkill(Slot);
    if (!IsUnlocked(Slot) || GetCooldownRemaining(Slot) > 0.f) return false;
    if (!User->GetAttributes()->SpendStamina(Skill->StaminaCost)) return false;
    ReadyTime[Slot] = Now + Skill->Cooldown;
    Skill->Execute(User, this);          // нақты не істейтінін стратегия шешеді
    return true;
}""", "5-листинг — Components/SoraSkillComponent.cpp",
        "дағдылар қатты ерекшеленеді (серпіліс, айналмалы соққы, емдеу, кешіктірілген жарылыс), ал оларды іске қосу ережелері бірдей. "
        "Стратегия «қашан болады» мен «не болады» дегенді бөледі.",
        "1–4 пернелері; дағдылар 1–4 деңгейлерде ашылады, мәзірде (I) дағды ұпайларымен дәрежесі көтеріледі.")

pattern(6, "Observer", "Бақылаушы", "05_observer.png",
        "жариялаушы объект жазылушыларға олардың кім екенін білмей өзгерістер туралы хабарлайды.",
        "Unreal делегаттары: OnHealthChanged, OnLevelUp, OnDeath, OnHitLanded, OnItemAdded, OnQuestChanged. "
        "HUD жолақтар мен хабарламаларды салады, кейіпкер жаңа деңгейде автосақталады, Сіңіру шкаласы "
        "соққылардан өседі, жаулар өлгенде квест оларды есептейді.",
        """
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSoraOnLevelUp, int32, NewLevel);

// жариялаушы
void USoraAttributeComponent::LevelUp()
{
    ++Level; ++SkillPoints;
    OnLevelUp.Broadcast(Level);
}

// жазылушылар
Attributes->OnLevelUp.AddDynamic(HUD, &ASoraHUD::HandlePlayerLevelUp);   // баннер
Attributes->OnLevelUp.AddDynamic(Hero, &ASoraPlayerCharacter::HandleLevelUpSave); // сақтау""",
        "6-листинг — Components/SoraAttributeComponent.h",
        "сипаттамалар интерфейс пен сақтау туралы ештеңе білмейді, сондықтан оларды кейіпкерге, жауларға, бас жауға және NPC-ге қайта қолдануға болады.",
        "деңгей алыңыз: «УРОВЕНЬ 2» баннері шығады, жолақтар жаңарады, ойын автоматты түрде сақталады.")

pattern(7, "Abstract Factory", "Абстрактілі фабрика", "06_abstract_factory.png",
        "өзара байланысты объектілер отбасыларын олардың нақты кластарын көрсетпей жасайды.",
        "CreateGrunt / CreateElite / CreateBoss әдістері бар ISoraEnemyFactory. Кадзэмура аралының фабрикасы Кагэ көлеңкелерін, "
        "Кагэ-самурайды және Цукиёми-но Кагэні жасайды; Раймэй аралының фабрикасы — жылдам Райкагэ, Найзағай они және "
        "Хаягами. Квест пен бас жау (көмек шақыру) ағымдағы аралдың фабрикасынан «қатардағы жауды» сұрайды.",
        """
const ISoraEnemyFactory& Factory = GetEnemyFactory();   // аралға байланысты
for (int32 i = 0; i < Count; ++i)
{
    const bool bElite = (i == Count - 1);
    ASoraEnemyCharacter* Enemy = bElite ? Factory.CreateElite(World, Loc)
                                        : Factory.CreateGrunt(World, Loc);
}""", "7-листинг — Quests/SoraQuestSubsystem.cpp",
        "бір аралдың жаулары бір-бірімен үйлесуі керек (түсі, жылдамдығы, бас жау). Жаңа арал қосу — "
        "бір жаңа фабрика класы ғана, квесттер өзгермейді.",
        "-SoraIsland=2 параметрімен іске қосу сол сюжетті найзағай аралының жауларымен және Хаягами бас жауымен береді.")

pattern(8, "Prototype", "Прототип", "07_prototype.png",
        "жаңа объектілерді дайын үлгіні көшіру арқылы жасайды.",
        "базада заттардың үлгілері сақталады (катаналар, сауыт, тұмарлар, тамақ). Түскен зат — үлгінің көшірмесі, "
        "содан кейін оның сиректігі анықталып, сипаттамалары жау деңгейіне қарай қайта есептеледі.",
        """
FSoraItem FSoraItemDatabase::RollDrop(int32 EnemyLevel, bool bBoss) const
{
    FSoraItem Item = Clone(EquipmentIds[FMath::RandRange(0, EquipmentIds.Num() - 1)]);
    // КӨШІРМЕНІ өзгертеміз, базадағы үлгіге тиіспейміз
    const float Roll = FMath::FRand() + (bBoss ? 0.55f : 0.f);
    Item.Rarity = Roll > 0.97f ? ESoraRarity::Legendary : Roll > 0.85f ? ESoraRarity::Epic
                : Roll > 0.55f ? ESoraRarity::Rare : ESoraRarity::Common;
    const float RarityMul = 1.f + 0.35f * static_cast<int32>(Item.Rarity);
    const float LevelMul = 1.f + 0.12f * (EnemyLevel - 1);
    Item.Attack = FMath::RoundToFloat(Item.Attack * RarityMul * LevelMul);
    return Item;
}""", "8-листинг — Items/SoraItem.cpp",
        "9 үлгіден жүздеген әртүрлі зат шығады; әрқайсысын қолмен жасаудың қажеті жоқ.",
        "жаулардан жарқыраған кристалдар түседі: ақ (қарапайым), көк (сирек), күлгін, алтын.")

pattern(9, "Bridge", "Көпір", "08_bridge.png",
        "абстракция мен іске асыруды бөледі, сонда олар бір-біріне тәуелсіз өзгере алады.",
        "қару (USoraWeapon: катана, одати, танто) жүздің ҚАЛАЙ ұратынын анықтайды — зақым, қашықтық, жылдамдық. "
        "Стихия (USoraElement: жел, көлеңке, ай) тигенде НЕ болатынын анықтайды. Қару стихияға сілтемені сақтайды — "
        "бұл «көпір» болып табылады.",
        """
void USoraWeapon::OnHit(AActor* Attacker, AActor* Target, float Damage) const
{
    Element->ApplyHitEffect(Attacker, Target, Damage);   // көпір
}

void USoraElement_Wind::ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const
{   // жел жауды лақтырады
    const FVector Dir = (Target->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
    Cast<ACharacter>(Target)->LaunchCharacter(Dir * 260.f + FVector(0, 0, 80), false, false);
}

// Кадзэ катанасы = Katana x Wind,  Раймэй одатиі = Odachi x Moon""", "9-листинг — Combat/SoraWeapon.cpp",
        "3 қару × 3 стихия бар болғаны 6 кластан 9 нұсқа береді. Көпірсіз 9 класс керек болар еді, "
        "ал әр жаңа стихия сайын тағы үш класс.",
        "мәзірде (I) «Клинок: Катана (Ветер)» жолы; Одатиді киіңіз — соққылар баяулайды, бірақ алысқа және күштірек тиеді.")

# ============================== 4. БІРГЕ ==============================
doc.add_heading("4. Үлгілер бірге қалай жұмыс істейді", 1)
p("Жауға бір соққы бірнеше үлгіден қатарынан өтеді:")
table([
    ["Қадам", "Не болады", "Үлгі"],
    ["1", "ТСБ → USoraCommand_LightAttack объектісі (кейіпкер бос болмаса — буфер)", "Command"],
    ["2", "Қару зақым мен қашықтықты арттырады, стихия әсер қосады", "Bridge"],
    ["3", "Жаудың денсаулығы азаяды → OnHealthChanged оқиғасы → HUD, жарқыл", "Observer"],
    ["4", "Тұрыс бұзылды → жау Stagger күйіне өтеді", "State"],
    ["5", "Сіңіру шкаласы толды → «Кюсю» дағдысы кейіпкерді емдейді", "Strategy"],
    ["6", "Жау өлді → базадан сиректігі анықталған зат клондалады", "Prototype + Singleton"],
    ["7", "Квест өлтіруді есептеді → арал фабрикасынан келесі толқын", "Singleton + Abstract Factory"],
    ["8", "Жаңа деңгей → фасад арқылы автосақтау", "Observer + Facade"],
], widths=[1.4, 10.8, 4.3])
p("Қосымша Template Method (үлгілік әдіс) қолданылған: бас жау базалық жаудың TrySpecialAttack() «ілмегін» "
  "қайта анықтап, өзінің тәсілдерін қосады — ай соққысы, көлеңкелі серпіліс, жарты ай толқыны.")

# ============================== 5. ТЕСТІЛЕУ ==============================
doc.add_heading("5. Тестілеу", 1)
p("Тексеру үшін автотест жазылды: ойын -SoraAutoTest параметрімен іске қосылып, аралды өзі өтеді — "
  "басты экранды ашады, ақсақалға барады, диалогты оқиды, толқынды жеңеді, қайтып келеді, Аспан жарығына кіреді, "
  "бас жауды жеңеді, мәзірді ашады және әр кезеңде скриншот түсіреді.")
table([
    ["Тексеру", "Нәтиже"],
    ["C++ компиляциясы (Build.bat)", "сәтті, 0 қате"],
    ["Деңгей мен материалдарды Python-скриптпен құрастыру", "сәтті, 0 қате"],
    ["1-аралды толық өту (автотест)", "~2 минут, «Арал тазартылды» тапсырмасы, 4-деңгейлі кейіпкер"],
    ["2-арал (-SoraIsland=2, басқа фабрика)", "өтілді, Хаягами бас жауы"],
    ["Сақтау / жүктеу", "деңгей, тәжірибе, жабдық, дағдылар және квест қадамы қалпына келеді"],
    ["Жылдам көрнекі тексеру (-SoraQuick)", "басты экран, кеңестер, үзіліс, диалог — ~20 секундта скриншоттар"],
    ["Жүрістің бірқалыптылығы (жамбас ығысуын өлшеу)", "0,3 см — серпілістер жоқ"],
    ["Бөлек .exe жинағы", "Unreal-сыз іске қосылады"],
], widths=[8, 8.5])
image(os.path.join(SHOTS, "08_ending.png"), "Финал: арал тазартылды, эпилог және титрлер", 15)

# ============================== ҚОРЫТЫНДЫ ==============================
doc.add_heading("Қорытынды", 1)
p("Unreal Engine 5.8 және C++ негізінде «Сора но Сэкай: Жарылған аспан» экшен-RPG ойыны жасалды. Тоғыз үлгінің бәрі "
  "нақты механикаларда қолданылған: енгізу (Command), ЖИ (State), дағдылар (Strategy), оқиғалар (Observer), "
  "арал жаулары (Abstract Factory), олжа (Prototype), қару мен стихиялар (Bridge), сақтау мен мәзір (Facade), "
  "заттар базасы мен сюжет (Singleton). Соның арқасында жаңа аралдар, дағдылар, стихиялар және жау күйлері "
  "бар кодты қайта жазбай, бөлек кластар ретінде қосылады.")
p("Әрі қарай дамыту: жаңа аралдар (фабрикалар дайын), серік Юна Сиранэ, кейіпкерлердің аниме-модельдері, "
  "Niagara эффектілері.")

# ============================== ҚОСЫМШАЛАР ==============================
page_break()
doc.add_heading("А қосымшасы. Үлгілерді кодтан қайдан табуға болады", 1)
table([
    ["Үлгі", "Файлдар (Source/SoraNoSekai/…)"],
    ["Singleton", "Items/SoraItem.h (FSoraItemDatabase::Get), Quests/SoraQuestSubsystem.h"],
    ["Facade", "Core/SoraGameFacade.h/.cpp"],
    ["Command", "Input/SoraCommand.h/.cpp, Characters/SoraPlayerCharacter.cpp (RunCommand)"],
    ["State", "AI/SoraEnemyState.h/.cpp, Characters/SoraEnemyCharacter.cpp (SetState)"],
    ["Strategy", "Skills/SoraSkill.h/.cpp, Components/SoraSkillComponent.cpp"],
    ["Observer", "Components/SoraAttributeComponent.h (делегаттар), UI/SoraHUD.cpp, Quests/SoraQuestSubsystem.h"],
    ["Abstract Factory", "World/SoraEnemyFactory.h/.cpp"],
    ["Prototype", "Items/SoraItem.h/.cpp (Clone, RollDrop)"],
    ["Bridge", "Combat/SoraWeapon.h/.cpp"],
], widths=[3.3, 13.2])
doc.add_heading("Б қосымшасы. Басқару", 1)
table([
    ["Перне", "Әрекет"],
    ["WASD / тінтуір", "қозғалыс / камера"], ["ТСБ / ТОБ", "соққы (комбо) / ауыр соққы"], ["Alt немесе C", "жалтару"],
    ["Shift", "жүгіру"], ["Tab / дөңгелек", "нысананы ұстау"], ["1 / 2 / 3 / 4", "дағдылар"], ["E", "сөйлесу, әрі қарай"],
    ["Q", "жылдам емдеу"], ["I", "кейіпкер мәзірі (үзіліс)"], ["Esc / P", "үзіліс мәзірі: графика, дыбыс, FPS, шығу"],
], widths=[4, 12.5])
p("Ескерту: ойынның интерфейсі орыс тілінде, сондықтан скриншоттардағы жазулар орысша.", italic=True, indent=False, size=11)

doc.save(OUT)
print("saved", OUT)
