"""Шпаргалка к защите «Сора но Сэкай» (python-docx)."""
import os
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.oxml.ns import qn

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "Шпаргалка_к_защите.docx")

doc = Document()
sec = doc.sections[0]
sec.left_margin = sec.right_margin = Cm(1.8)
sec.top_margin = sec.bottom_margin = Cm(1.5)
st = doc.styles["Normal"]
st.font.name = "Calibri"
st.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")
st.font.size = Pt(11.5)
st.paragraph_format.space_after = Pt(3)

ACCENT = RGBColor(0x1D, 0x4E, 0xD8)


def h(text, lvl=1):
    par = doc.add_heading(text, lvl)
    for r in par.runs:
        r.font.color.rgb = ACCENT
        r.font.name = "Calibri"


def para(parts):
    par = doc.add_paragraph()
    for text, bold in parts:
        run = par.add_run(text)
        run.bold = bold


def bl(items):
    for it in items:
        if isinstance(it, tuple):
            par = doc.add_paragraph(style="List Bullet")
            par.add_run(it[0]).bold = True
            par.add_run(it[1])
        else:
            doc.add_paragraph(it, style="List Bullet")


h("Шпаргалка к защите: «Сора но Сэкай: Расколотое небо»", 0)

h("1. Сценарий защиты (5–7 минут)")
bl([
    ("Вступление (30 с): ", "«Мы сделали action RPG на Unreal Engine 5.8, вся логика на C++. "
                            "В архитектуре 9 паттернов, каждый решает реальную задачу игры»."),
    ("Показ игры (2–3 мин): ", "титульный экран → поговорить со старейшиной (E) → бой: комбо ЛКМ, уворот Alt, навыки 1–2 → "
                               "лут → меню I (снаряжение, навыки) → Трещина → босс."),
    ("Паттерны (2–3 мин): ", "пройтись по слайдам 6–14: на каждом UML + одна фраза «зачем»."),
    ("Тестирование (30 с): ", "«Автотест сам проходит остров за минуту и делает скриншоты»."),
    ("Финал: ", "«Новые острова, навыки и стихии добавляются отдельными классами — архитектура это позволяет»."),
])

h("2. Паттерны простыми словами")
pats = [
    ("Singleton (Одиночка)", "один объект на всю игру.",
     "FSoraItemDatabase::Get() — база предметов; USoraQuestSubsystem — сюжет.",
     "Чтобы не было двух баз предметов или двух менеджеров квестов."),
    ("Facade (Фасад)", "простая «кнопка» вместо сложной системы.",
     "USoraGameFacade: NewGame, ContinueGame, SaveGame, HasSave…",
     "Меню не знает, как устроены сохранения и квесты."),
    ("Command (Команда)", "действие = объект.",
     "USoraCommand_LightAttack, _Dodge, _Skill… + USoraCommandInvoker.",
     "Буфер ввода: удар, нажатый во время уворота, выполнится после него."),
    ("State (Состояние)", "каждое поведение — отдельный класс.",
     "USoraEnemyState_Idle / Chase / Attack / Stagger / Dead.",
     "Вместо огромного switch; новое состояние — новый класс."),
    ("Strategy (Стратегия)", "взаимозаменяемые алгоритмы.",
     "USoraSkill: KazeGiri, Tsumuji, Kyushu, KageNoHoko — у каждого свой Execute().",
     "Компонент навыков проверяет кулдаун, а что делает навык — решает стратегия."),
    ("Observer (Наблюдатель)", "подписка на события.",
     "Делегаты OnHealthChanged, OnLevelUp, OnDeath, OnItemAdded, OnQuestChanged.",
     "HUD и сохранение реагируют сами, характеристики о них не знают."),
    ("Abstract Factory (Абстрактная фабрика)", "фабрика целого семейства объектов.",
     "ISoraEnemyFactory → FKazemuraEnemyFactory, FRaimeiEnemyFactory (рядовой, элита, босс).",
     "Новый остров = новая фабрика, квесты не меняются. Демо: -SoraIsland=2."),
    ("Prototype (Прототип)", "новый объект = копия образца.",
     "FSoraItemDatabase::Clone / RollDrop — копия шаблона + бросок редкости.",
     "Из 9 шаблонов получаются сотни разных предметов."),
    ("Bridge (Мост)", "две независимые иерархии, связанные ссылкой.",
     "USoraWeapon (катана, одати, танто) → USoraElement (ветер, тень, луна).",
     "3 × 3 = 9 вариантов из 6 классов, а не 9 классов."),
]
for name, simple, where, why in pats:
    h(name, 2)
    para([("Просто: ", True), (simple, False)])
    para([("В коде: ", True), (where, False)])
    para([("Зачем: ", True), (why, False)])

h("3. Вопросы преподавателя и ответы")
qa = [
    ("Чем Strategy отличается от State?",
     "Strategy выбирают снаружи (игрок жмёт клавишу навыка), стратегии не знают друг о друге. "
     "State переключается сам изнутри: Погоня сама решает перейти в Атаку."),
    ("Чем Bridge отличается от Strategy?",
     "В Bridge две иерархии развиваются независимо (оружие и стихия) и комбинируются. "
     "В Strategy одна иерархия алгоритмов подставляется в контекст."),
    ("Где тут Singleton, если в Unreal нет static Instance?",
     "FSoraItemDatabase — классический: приватный конструктор + static Get(). "
     "USoraQuestSubsystem — подсистема мира: движок гарантирует один экземпляр на мир."),
    ("Почему Command, а не просто вызов функции?",
     "Команду можно отложить (буфер ввода), записать в историю, привязать к любой клавише или кнопке геймпада."),
    ("Зачем Abstract Factory, если врагов можно создать через SpawnActor?",
     "Чтобы код квестов не знал конкретные классы. Квест просит «рядового», а фабрика острова решает, "
     "какой это враг, цвет, скорость. Остров 2 работает без изменения квестов."),
    ("Почему Observer через делегаты?",
     "Это встроенный механизм Unreal (DYNAMIC_MULTICAST_DELEGATE). Компонент характеристик рассылает событие, "
     "а HUD, сохранение и квесты подписываются."),
    ("Как сделаны анимации без Animation Blueprint?",
     "Свой класс USoraAnimInstance и прокси FAnimInstanceProxy на C++: он сам смешивает покой/шаг/бег по скорости "
     "и накладывает слой ударов. Анимации и персонаж — бесплатные с Mixamo."),
    ("Как проверяли, что всё работает?",
     "Автотест: игра запускается с -SoraAutoTest, сама проходит остров, делает скриншоты, пишет итог в лог."),
    ("Что было самым сложным?",
     "Анимация на чистом C++ и аниме-шейдер (контуры по глубине и нормалям)."),
]
for q, a in qa:
    para([("В: " + q, True)])
    para([("О: ", True), (a, False)])

h("4. Управление (на случай показа)")
bl(["WASD — движение, мышь — камера", "ЛКМ — удар (комбо), ПКМ — тяжёлый удар", "Alt / C — уворот, Shift — бег",
    "Tab — захват цели", "1–4 — навыки", "E — говорить / далее", "Q — лечение", "I — меню персонажа",
    "Esc / P — пауза (графика, громкость, FPS)", "Запуск без Unreal: Build\\Windows\\SoraNoSekai.exe"])

doc.save(OUT)
print("saved", OUT)
