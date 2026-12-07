"""Генерирует отчёт по проекту RANK E в формате Word (.docx)."""
import os
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SHOTS = os.path.join(ROOT, "screenshots")
UML = os.path.join(ROOT, "uml")
OUT = os.path.join(ROOT, "Отчёт_RANK_E.docx")

doc = Document()
sec = doc.sections[0]
sec.page_height, sec.page_width = Cm(29.7), Cm(21)
sec.left_margin, sec.right_margin = Cm(2.5), Cm(1.5)
sec.top_margin, sec.bottom_margin = Cm(2), Cm(2)

normal = doc.styles["Normal"]
normal.font.name = "Times New Roman"
normal.font.size = Pt(13)
normal.element.rPr.rFonts.set(qn("w:eastAsia"), "Times New Roman")
normal.paragraph_format.line_spacing = 1.25
normal.paragraph_format.space_after = Pt(4)

for lvl, size in ((1, 17), (2, 14.5), (3, 13)):
    st = doc.styles[f"Heading {lvl}"]
    st.font.name = "Times New Roman"
    st.element.rPr.rFonts.set(qn("w:eastAsia"), "Times New Roman")
    st.font.size = Pt(size)
    st.font.bold = True
    st.font.color.rgb = RGBColor(0x0F, 0x2A, 0x5C)
    st.paragraph_format.space_before = Pt(14 if lvl == 1 else 10)
    st.paragraph_format.space_after = Pt(6)

fig_no = [0]


def p(text, bold=False, italic=False, align=None, size=None, indent=True):
    par = doc.add_paragraph()
    if indent:
        par.paragraph_format.first_line_indent = Cm(1.0)
    if align:
        par.alignment = align
    else:
        par.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    run = par.add_run(text)
    run.bold, run.italic = bold, italic
    if size:
        run.font.size = Pt(size)
    return par


def rich(parts):
    """parts: [(текст, жирный)]"""
    par = doc.add_paragraph()
    par.paragraph_format.first_line_indent = Cm(1.0)
    par.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    for t, b in parts:
        par.add_run(t).bold = b
    return par


def bullets(items):
    for it in items:
        par = doc.add_paragraph(style="List Bullet")
        par.paragraph_format.space_after = Pt(2)
        if isinstance(it, tuple):
            par.add_run(it[0]).bold = True
            par.add_run(it[1])
        else:
            par.add_run(it)


def shade(par, color="F1F5F9"):
    pPr = par._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), color)
    pPr.append(shd)


def code(text, title=None):
    if title:
        cap = doc.add_paragraph()
        r = cap.add_run(title)
        r.italic = True
        r.font.size = Pt(10.5)
        r.font.color.rgb = RGBColor(0x47, 0x55, 0x69)
        cap.paragraph_format.space_after = Pt(0)
    for line in text.strip("\n").split("\n"):
        par = doc.add_paragraph()
        par.paragraph_format.space_after = Pt(0)
        par.paragraph_format.line_spacing = 1.0
        par.paragraph_format.left_indent = Cm(0.3)
        shade(par)
        r = par.add_run(line if line else " ")
        r.font.name = "Consolas"
        r.element.rPr.rFonts.set(qn("w:eastAsia"), "Consolas")
        r.font.size = Pt(9)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)


def image(path, caption, width=16.0):
    if not os.path.exists(path):
        return
    doc.add_picture(path, width=Cm(width))
    doc.paragraphs[-1].alignment = WD_ALIGN_PARAGRAPH.CENTER
    fig_no[0] += 1
    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = cap.add_run(f"Рисунок {fig_no[0]} — {caption}")
    r.italic = True
    r.font.size = Pt(11)


def table(rows, widths=None, header=True):
    t = doc.add_table(rows=len(rows), cols=len(rows[0]))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, row in enumerate(rows):
        for j, val in enumerate(row):
            cell = t.cell(i, j)
            cell.text = ""
            run = cell.paragraphs[0].add_run(str(val))
            run.font.size = Pt(10.5)
            if header and i == 0:
                run.bold = True
                tcPr = cell._tc.get_or_add_tcPr()
                shd = OxmlElement("w:shd")
                shd.set(qn("w:val"), "clear")
                shd.set(qn("w:fill"), "DBEAFE")
                tcPr.append(shd)
            if widths:
                cell.width = Cm(widths[j])
    doc.add_paragraph()


def page_break():
    doc.add_paragraph().add_run().add_break(WD_BREAK.PAGE)


def pattern(num, name, ru, uml, idea, where, listing, listing_title, why, demo):
    doc.add_heading(f"3.{num} {name} ({ru})", 2)
    rich([("Суть паттерна. ", True), (idea, False)])
    rich([("Применение в игре. ", True), (where, False)])
    image(os.path.join(UML, uml), f"UML-диаграмма паттерна {name}")
    code(listing, listing_title)
    rich([("Почему именно здесь. ", True), (why, False)])
    rich([("Как увидеть в игре. ", True), (demo, False)])


OUT = os.path.join(ROOT, "Отчёт_Sora_no_Sekai.docx")

# ============================== ТИТУЛЬНЫЙ ЛИСТ ==============================
p("Министерство науки и высшего образования Республики Казахстан", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("_______________________________________________", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("(название университета)", italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=10, indent=False)
for _ in range(5):
    doc.add_paragraph()
p("ОТЧЁТ ПО ПРОЕКТУ", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=20, indent=False)
p("по дисциплине «Паттерны проектирования»", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
doc.add_paragraph()
p("Тема: «Рөлдік ойын қозғалтқышы (RPG game engine)»", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=15, indent=False)
p("СОРА НО СЭКАЙ: Расколотое небо — action RPG на Unreal Engine 5.8 (C++)", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
p("Паттерны: Singleton, Facade, Command, State, Strategy, Observer, Abstract Factory, Prototype, Bridge",
  italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=11.5, indent=False)
for _ in range(6):
    doc.add_paragraph()
p("Выполнил: ______________________", align=WD_ALIGN_PARAGRAPH.RIGHT, indent=False)
p("Проверил: ______________________", align=WD_ALIGN_PARAGRAPH.RIGHT, indent=False)
for _ in range(4):
    doc.add_paragraph()
p("Алматы, 2026", align=WD_ALIGN_PARAGRAPH.CENTER, indent=False)
page_break()

# ============================== СОДЕРЖАНИЕ ==============================
doc.add_heading("Содержание", 1)
for line in ["Введение", "1. Описание игры", "2. Архитектура и технологии", "3. Паттерны проектирования (9)",
             "   3.1 Singleton   3.2 Facade   3.3 Command", "   3.4 State   3.5 Strategy   3.6 Observer",
             "   3.7 Abstract Factory   3.8 Prototype   3.9 Bridge", "4. Как паттерны работают вместе",
             "5. Тестирование", "Заключение", "Приложение А. Где искать паттерны в коде", "Приложение Б. Управление"]:
    p(line, indent=False)
page_break()

# ============================== ВВЕДЕНИЕ ==============================
doc.add_heading("Введение", 1)
p("Цель проекта — создать игровой движок жанра RPG и на его основе полноценную игру, в которой "
  "архитектура построена на девяти классических паттернах проектирования. Паттерны применены не «для галочки»: "
  "каждый решает конкретную задачу игры — от обработки нажатий до выбора врагов для острова.")
p("Игра «Сора но Сэкай: Расколотое небо» (空の世界 — «мир неба») написана на C++ в Unreal Engine 5.8. "
  "Это action RPG от третьего лица: бой с комбо и уворотами, прокачка, навыки, снаряжение с редкостью, "
  "квесты, диалоги, босс с двумя фазами, сохранения и титульный экран.")
rich([("Задачи проекта: ", True), ("1) спроектировать модульную архитектуру; 2) реализовать 9 паттернов на реальных "
       "игровых механиках; 3) обеспечить автоматическую проверку игры; 4) подготовить UML-диаграммы и документацию.", False)])

# ============================== 1. ИГРА ==============================
doc.add_heading("1. Описание игры", 1)
doc.add_heading("1.1 Сюжет и мир", 2)
p("Мир Сора — острова, парящие над бездной облаков. Сто лет назад небо раскололось, и из трещин (Хибики) "
  "полезли твари Кагэ. Кайто Амэмия — страж, изгнанный из Небесного Храма за то, что его меч Кураимэ "
  "поглощает тьму врагов. Эта запретная сила — единственное, что может закрыть трещины.")
image(os.path.join(SHOTS, "01_title.png"), "Титульный экран: вид на остров Кадзэмура", 15)
image(os.path.join(SHOTS, "04_wave.png"), "Бой с волной Кагэ и Кагэ-самураем", 15)
doc.add_heading("1.2 Игровой процесс", 2)
bullets([
    "Бой: комбо из трёх ударов, тяжёлый удар, уворот с кадрами неуязвимости, захват цели, микропауза при попадании.",
    "Навыки: 4 активных навыка на клавишах 1–4 и шкала «Поглощения», которая наполняется от нанесённого урона.",
    "RPG: уровни и опыт, характеристики (Сила, Ловкость, Дух), очки навыков, ранги навыков.",
    "Снаряжение: оружие, броня, амулет; лут четырёх редкостей выпадает из врагов.",
    "Сюжет острова: старейшина Сайго → волна Кагэ → Трещина неба → босс Цукиёми-но Кагэ (2 фазы).",
    "Сохранения: автосохранение при новом уровне и смене задания, титульный экран «Новая игра / Продолжить».",
    "Меню паузы: качество графики (Низкая…Ультра), громкость, счётчик FPS, выход в главное меню.",
    "Диалоги: печать текста по буквам, камера наезжает на собеседника, портреты персонажей.",
    "Звук: процедурно синтезированные эффекты, ветер, спокойная и боевая музыка с плавной сменой.",
    "Мир: остров Кадзэмура из бесплатных CC0-моделей (Quaternius) — сакуры, трава, тории, рынок, лепестки в воздухе.",
])
image(os.path.join(SHOTS, "03_dialogue.png"), "Диалог со старейшиной Сайго в стиле манхвы", 15)
image(os.path.join(SHOTS, "06_boss_phase2.png"), "Вторая фаза босса: призыв теней", 15)
image(os.path.join(SHOTS, "10_menu.png"), "Меню персонажа: характеристики, снаряжение, навыки", 15)

# ============================== 2. АРХИТЕКТУРА ==============================
doc.add_heading("2. Архитектура и технологии", 1)
table([
    ["Компонент", "Решение"],
    ["Движок", "Unreal Engine 5.8.4, освещение Lumen, объёмные облака, туман"],
    ["Язык", "C++ (вся игровая логика), Python (сборка уровня и материалов в редакторе)"],
    ["Анимация", "собственный C++-граф анимации (FAnimInstanceProxy): смешивание покой/шаг/бег + слой действий"],
    ["Графика", "пост-эффект в аниме-стиле (контуры + мультяшные тени), написан на HLSL"],
    ["Интерфейс", "HUD на Canvas: скошенные полоски, диалоги, меню, титульный экран — без ассетов виджетов"],
    ["Ассеты", "персонаж и 49 анимаций Mixamo; природа и реквизит Quaternius (CC0); звук и музыка синтезированы кодом"],
    ["Сборка", "отдельная игра SoraNoSekai.exe (Shipping), запускается без Unreal"],
], widths=[3.5, 13])
p("Код разбит на модули: Characters, Components, Combat, Skills, Items, Input, AI, World, Quests, UI, Core, "
  "Animation, FX. Модули связаны через события (Observer), фасад и фабрики, поэтому их можно менять независимо.")
image(os.path.join(UML, "00_architecture.png"), "Архитектура проекта", 16.5)

# ============================== 3. ПАТТЕРНЫ ==============================
doc.add_heading("3. Паттерны проектирования", 1)
p("Ниже для каждого паттерна: суть, где он применён в игре, UML-диаграмма, фрагмент реального кода, "
  "почему он нужен именно здесь и как его увидеть во время игры.")

pattern(1, "Singleton", "Одиночка", "01_singleton.png",
        "гарантирует, что у класса есть ровно один экземпляр, и даёт к нему глобальную точку доступа.",
        "база предметов FSoraItemDatabase — классический одиночка с приватным конструктором и статическим Get(); "
        "менеджер сюжета USoraQuestSubsystem — один на игровой мир, движок создаёт его сам, доступ через Get(world).",
        """
class FSoraItemDatabase
{
public:
    static const FSoraItemDatabase& Get()
    {
        static FSoraItemDatabase Instance;   // создаётся один раз
        return Instance;
    }
    FSoraItem Clone(FName Id) const;
private:
    FSoraItemDatabase();                     // нельзя создать снаружи
    TMap<FName, FSoraItem> Prototypes;
};

// где угодно:  FSoraItemDatabase::Get().RollDrop(EnemyLevel);""", "Листинг 1 — Items/SoraItem.h",
        "таблица предметов и состояние сюжета должны быть едиными для всей игры: две копии базы или два "
        "менеджера квестов привели бы к рассинхрону (враг засчитан в одном, а задание висит в другом).",
        "убить врага — счётчик «Изгнать Кагэ (3/5)» в правом верхнем углу растёт; лут всегда берётся из одной базы.")

pattern(2, "Facade", "Фасад", "02_facade.png",
        "даёт простой единый интерфейс к сложной группе подсистем.",
        "USoraGameFacade — восемь простых методов (NewGame, ContinueGame, SaveGame, HasSave, GetObjectiveText…). "
        "Титульный экран, HUD и герой обращаются только к фасаду, а он уже работает с сохранениями, квестами, "
        "фабриками врагов и баннерами HUD.",
        """
void USoraGameFacade::NewGame(ASoraPlayerCharacter* Hero)
{
    USoraSaveGame::Delete();
    USoraQuestSubsystem::Get(this)->SetStep(0);
    ShowBanner(GetIslandName().ToUpper(), TEXT("Остров Ветров"));
}

// титульный экран:
case 0: Game->NewGame(this); break;
case 1: Game->ContinueGame(this); break;
default: Game->QuitGame(); break;""", "Листинг 2 — Core/SoraGameFacade.cpp",
        "меню не должно знать, как устроены слоты сохранений и шаги квестов. Если поменять формат сохранения, "
        "меню и HUD не изменятся.",
        "титульный экран: «Новая игра», «Продолжить» (активна только если есть сохранение), «Выход».")

pattern(3, "Command", "Команда", "03_command.png",
        "превращает запрос (действие) в объект, который можно передать, отложить, сохранить в историю.",
        "каждое действие игрока — объект USoraCommand (удар, тяжёлый удар, уворот, навык, разговор, лечение). "
        "Клавиша знает только «какую команду запустить». Инвокер ведёт историю и буфер ввода: если герой "
        "в увороте, нажатый удар выполнится автоматически, как только уворот закончится (окно 0,3 с).",
        """
void USoraCommandInvoker::Run(USoraCommand* Command, ASoraPlayerCharacter* Hero, float Now)
{
    if (Command->Execute(Hero))
        History.Add(Command->GetName());
    else if (Command->IsBufferable())
    {
        Buffered = Command;      // повторим, когда герой освободится
        BufferedAt = Now;
    }
}

bool USoraCommand_Dodge::Execute(ASoraPlayerCharacter* Hero) { return Hero->Dodge(); }""",
        "Листинг 3 — Input/SoraCommand.cpp",
        "буфер ввода — стандарт для экшен-игр: без него нажатие «чуть раньше времени» просто теряется. "
        "Команды также отделяют раскладку клавиатуры и геймпада от логики героя.",
        "нажать ЛКМ во время уворота (Alt) — удар выполнится сразу после уворота.")

pattern(4, "State", "Состояние", "04_state.png",
        "позволяет объекту менять поведение при смене внутреннего состояния; каждое состояние — отдельный класс.",
        "ИИ врага: классы Idle, Chase, Attack, Stagger, Dead с методами Enter / Tick / Exit. Враг хранит таблицу "
        "состояний и в Tick только вызывает текущее. Переходы решают сами состояния.",
        """
void ASoraEnemyCharacter::SetState(ESoraEnemyState NewState)
{
    if (USoraEnemyState* Old = CurrentState()) Old->Exit(this);
    State = NewState;
    if (USoraEnemyState* New = CurrentState()) New->Enter(this);
}

void USoraEnemyState_Stagger::Enter(ASoraEnemyCharacter* E)
{
    E->GetCombat()->Interrupt();        // сбить замах
    E->PlayAnim(TEXT("Hit"), E->StaggerTime);
}""", "Листинг 4 — AI/SoraEnemyState.cpp",
        "вместо одного огромного switch каждое поведение лежит в своём классе; новое состояние (например, "
        "«отступление») добавляется без правки остальных.",
        "серия ударов ломает стойку врага — он вздрагивает (Stagger) и на полсекунды перестаёт атаковать.")

pattern(5, "Strategy", "Стратегия", "09_strategy.png",
        "определяет семейство взаимозаменяемых алгоритмов и позволяет выбирать их во время работы.",
        "навыки героя: USoraSkill с методом Execute(); конкретные стратегии — Кадзэ-гири (рывок), Цумудзи (вихрь), "
        "Кюсю (лечение и бафф), Кагэ-но Хоко (взрыв тьмы). Компонент навыков проверяет кулдаун, выносливость и "
        "шкалу Поглощения и вызывает Execute() у стратегии в слоте.",
        """
bool USoraSkillComponent::TryActivate(int32 Slot)
{
    USoraSkill* Skill = GetSkill(Slot);
    if (!IsUnlocked(Slot) || GetCooldownRemaining(Slot) > 0.f) return false;
    if (!User->GetAttributes()->SpendStamina(Skill->StaminaCost)) return false;
    ReadyTime[Slot] = Now + Skill->Cooldown;
    Skill->Execute(User, this);          // что именно делает — решает стратегия
    return true;
}""", "Листинг 5 — Components/SoraSkillComponent.cpp",
        "навыки сильно отличаются (рывок, круговой удар, лечение, отложенный взрыв), а правила их запуска "
        "одинаковые. Стратегия разделяет «когда можно» и «что происходит».",
        "клавиши 1–4; навыки открываются на 1–4 уровне, в меню (I) ранг повышается за очки навыков.")

pattern(6, "Observer", "Наблюдатель", "05_observer.png",
        "объект-издатель оповещает подписчиков об изменениях, не зная, кто они.",
        "делегаты Unreal: OnHealthChanged, OnLevelUp, OnDeath, OnHitLanded, OnItemAdded, OnQuestChanged. "
        "HUD рисует полоски и уведомления, герой автосохраняется при новом уровне, шкала Поглощения "
        "растёт от попаданий, враги считаются квестом при смерти.",
        """
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSoraOnLevelUp, int32, NewLevel);

// издатель
void USoraAttributeComponent::LevelUp()
{
    ++Level; ++SkillPoints;
    OnLevelUp.Broadcast(Level);
}

// подписчики
Attributes->OnLevelUp.AddDynamic(HUD, &ASoraHUD::HandlePlayerLevelUp);   // баннер
Attributes->OnLevelUp.AddDynamic(Hero, &ASoraPlayerCharacter::HandleLevelUpSave); // сохранение""",
        "Листинг 6 — Components/SoraAttributeComponent.h",
        "характеристики ничего не знают об интерфейсе и сохранениях, поэтому их можно переиспользовать для "
        "героя, врагов, босса и NPC.",
        "получить уровень: баннер «УРОВЕНЬ 2», полоски обновляются, игра автоматически сохраняется.")

pattern(7, "Abstract Factory", "Абстрактная фабрика", "06_abstract_factory.png",
        "создаёт семейства связанных объектов, не указывая их конкретные классы.",
        "ISoraEnemyFactory с методами CreateGrunt / CreateElite / CreateBoss. Фабрика острова Кадзэмура создаёт "
        "теней Кагэ, Кагэ-самурая и Цукиёми-но Кагэ; фабрика острова Раймэй — быстрых Райкагэ, Громового óни и "
        "Хаягами. Квест и босс (призыв подмоги) просят «рядового» у фабрики текущего острова.",
        """
const ISoraEnemyFactory& Factory = GetEnemyFactory();   // зависит от острова
for (int32 i = 0; i < Count; ++i)
{
    const bool bElite = (i == Count - 1);
    ASoraEnemyCharacter* Enemy = bElite ? Factory.CreateElite(World, Loc)
                                        : Factory.CreateGrunt(World, Loc);
}""", "Листинг 7 — Quests/SoraQuestSubsystem.cpp",
        "враги острова должны сочетаться между собой (цвет, скорость, босс). Добавление нового острова — "
        "это один новый класс фабрики, квесты не меняются.",
        "запуск с параметром -SoraIsland=2 даёт тот же сюжет с врагами грозового острова и боссом Хаягами.")

pattern(8, "Prototype", "Прототип", "07_prototype.png",
        "создаёт новые объекты копированием готового образца.",
        "база хранит шаблоны предметов (катаны, броня, амулеты, еда). Выпавший предмет — копия шаблона, у которой "
        "затем бросается редкость и пересчитываются характеристики под уровень врага.",
        """
FSoraItem FSoraItemDatabase::RollDrop(int32 EnemyLevel, bool bBoss) const
{
    FSoraItem Item = Clone(EquipmentIds[FMath::RandRange(0, EquipmentIds.Num() - 1)]);
    Item.Rarity = RollRarity(bBoss);                 // меняем копию,
    const float Mul = (1 + 0.35f * (int)Item.Rarity) // шаблон не трогаем
                    * (1 + 0.12f * (EnemyLevel - 1));
    Item.Attack *= Mul;  Item.Defense *= Mul;  Item.MaxHealth *= Mul;
    return Item;
}""", "Листинг 8 — Items/SoraItem.cpp",
        "из 9 шаблонов получаются сотни разных предметов; создавать каждый вручную не нужно.",
        "из врагов выпадают светящиеся кристаллы: белые (обычные), синие (редкие), фиолетовые, золотые.")

pattern(9, "Bridge", "Мост", "08_bridge.png",
        "разделяет абстракцию и реализацию, чтобы они изменялись независимо.",
        "оружие (USoraWeapon: катана, одати, танто) задаёт, КАК бьёт клинок — урон, дальность, скорость. "
        "Стихия (USoraElement: ветер, тень, луна) задаёт, ЧТО происходит при попадании. Оружие хранит ссылку "
        "на стихию — это и есть «мост».",
        """
void USoraWeapon::OnHit(AActor* Attacker, AActor* Target, float Damage) const
{
    Element->ApplyHitEffect(Attacker, Target, Damage);   // мост
}

void USoraElement_Wind::ApplyHitEffect(AActor* A, AActor* T, float Dmg) const
{   // ветер отбрасывает врага
    Cast<ACharacter>(T)->LaunchCharacter(Dir * 260.f, false, false);
}

// Катана Кадзэ = Katana x Wind,  Одати Раймэй = Odachi x Moon""", "Листинг 9 — Combat/SoraWeapon.cpp",
        "3 оружия × 3 стихии дают 9 вариантов всего из 6 классов. Без моста понадобилось бы 9 классов, "
        "а с каждой новой стихией — ещё по три.",
        "в меню (I) строка «Клинок: Катана (Ветер)»; надеть Одати — удары медленнее, но дальше и сильнее.")

# ============================== 4. ВМЕСТЕ ==============================
doc.add_heading("4. Как паттерны работают вместе", 1)
p("Один удар по врагу проходит через несколько паттернов подряд:")
table([
    ["Шаг", "Что происходит", "Паттерн"],
    ["1", "ЛКМ → объект USoraCommand_LightAttack (или буфер, если герой занят)", "Command"],
    ["2", "Оружие увеличивает урон и дальность, стихия добавляет эффект", "Bridge"],
    ["3", "Здоровье врага падает → событие OnHealthChanged → HUD, вспышка", "Observer"],
    ["4", "Стойка сломана → враг переходит в состояние Stagger", "State"],
    ["5", "Шкала Поглощения заполнена → навык «Кюсю» лечит героя", "Strategy"],
    ["6", "Враг погиб → из базы клонируется предмет с броском редкости", "Prototype + Singleton"],
    ["7", "Квест засчитал убийство → следующая волна от фабрики острова", "Singleton + Abstract Factory"],
    ["8", "Новый уровень → автосохранение через фасад", "Observer + Facade"],
], widths=[1.2, 11, 4.3])
p("Дополнительно применён шаблонный метод (Template Method): босс переопределяет «крючок» "
  "TrySpecialAttack() базового врага и добавляет свои приёмы — удар луны, теневой рывок, волну полумесяца.")

# ============================== 5. ТЕСТЫ ==============================
doc.add_heading("5. Тестирование", 1)
p("Для проверки написан автотест: игра запускается с параметром -SoraAutoTest и сама проходит остров — "
  "открывает титульный экран, идёт к старейшине, читает диалог, зачищает волну, возвращается, входит в "
  "Трещину неба, побеждает босса, открывает меню и делает скриншоты на каждом этапе.")
table([
    ["Проверка", "Результат"],
    ["Компиляция C++ (Build.bat)", "успешно, 0 ошибок"],
    ["Сборка уровня и материалов скриптом Python", "успешно, 0 ошибок"],
    ["Полное прохождение острова 1 (автотест)", "~55 секунд, задание «Остров очищен», герой 4 уровня"],
    ["Остров 2 (-SoraIsland=2, другая фабрика)", "пройден, босс Хаягами"],
    ["Сохранение / загрузка", "уровень, опыт, снаряжение, навыки и шаг квеста восстанавливаются"],
    ["Быстрая визуальная проверка (-SoraQuick)", "титул, подсказки, пауза, диалог — скриншоты за ~20 секунд"],
    ["Плавность ходьбы (замер смещения бёдер)", "0,3 см — рывков нет"],
], widths=[8, 8.5])
image(os.path.join(SHOTS, "08_ending.png"), "Финал: остров очищен, эпилог и титры", 15)

# ============================== ЗАКЛЮЧЕНИЕ ==============================
doc.add_heading("Заключение", 1)
p("Создана action RPG «Сора но Сэкай: Расколотое небо» на Unreal Engine 5.8 и C++. Все девять паттернов "
  "применены на реальных механиках: ввод (Command), ИИ (State), навыки (Strategy), события (Observer), "
  "враги островов (Abstract Factory), лут (Prototype), оружие и стихии (Bridge), сохранения и меню (Facade), "
  "база предметов и сюжет (Singleton). Благодаря этому новые острова, навыки, стихии и состояния врагов "
  "добавляются отдельными классами без переписывания существующего кода.")
p("Дальнейшее развитие: новые острова (фабрики уже готовы), спутница Юна Сиранэ, аниме-модели персонажей, "
  "звук и эффекты Niagara.")

# ============================== ПРИЛОЖЕНИЯ ==============================
page_break()
doc.add_heading("Приложение А. Где искать паттерны в коде", 1)
table([
    ["Паттерн", "Файлы (Source/SoraNoSekai/…)"],
    ["Singleton", "Items/SoraItem.h (FSoraItemDatabase::Get), Quests/SoraQuestSubsystem.h"],
    ["Facade", "Core/SoraGameFacade.h/.cpp"],
    ["Command", "Input/SoraCommand.h/.cpp, Characters/SoraPlayerCharacter.cpp (RunCommand)"],
    ["State", "AI/SoraEnemyState.h/.cpp, Characters/SoraEnemyCharacter.cpp (SetState)"],
    ["Strategy", "Skills/SoraSkill.h/.cpp, Components/SoraSkillComponent.cpp"],
    ["Observer", "Components/SoraAttributeComponent.h (делегаты), UI/SoraHUD.cpp, Quests/SoraQuestSubsystem.h"],
    ["Abstract Factory", "World/SoraEnemyFactory.h/.cpp"],
    ["Prototype", "Items/SoraItem.h/.cpp (Clone, RollDrop)"],
    ["Bridge", "Combat/SoraWeapon.h/.cpp"],
], widths=[3.3, 13.2])
doc.add_heading("Приложение Б. Управление", 1)
table([
    ["Клавиша", "Действие"],
    ["WASD / мышь", "движение / камера"], ["ЛКМ / ПКМ", "удар (комбо) / тяжёлый удар"], ["Alt или C", "уворот"],
    ["Shift", "бег"], ["Tab / колёсико", "захват цели"], ["1 / 2 / 3 / 4", "навыки"], ["E", "говорить, далее"],
    ["Q", "быстрое лечение"], ["I", "меню персонажа (пауза)"], ["Esc / P", "меню паузы: графика, громкость, FPS, выход"],
], widths=[4, 12.5])

doc.save(OUT)
print("saved", OUT)
