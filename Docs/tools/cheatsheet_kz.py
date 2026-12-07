"""Қорғауға арналған шпаргалка (қазақша)."""
import os
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.oxml.ns import qn

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "Шпаргалка_KZ.docx")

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
        par.add_run(text).bold = bold


def bl(items):
    for it in items:
        if isinstance(it, tuple):
            par = doc.add_paragraph(style="List Bullet")
            par.add_run(it[0]).bold = True
            par.add_run(it[1])
        else:
            doc.add_paragraph(it, style="List Bullet")


h("Қорғауға шпаргалка: «Сора но Сэкай: Жарылған аспан»", 0)

h("1. Қорғау сценарийі (5–7 минут)")
bl([
    ("Кіріспе (30 с): ", "«Біз Unreal Engine 5.8-де экшен-RPG жасадық, бүкіл логика C++ тілінде. "
                         "Архитектурада 9 үлгі бар, әрқайсысы ойынның нақты мәселесін шешеді»."),
    ("Ойынды көрсету (2–3 мин): ", "басты экран → ақсақалмен сөйлесу (E) → шайқас: ТСБ комбо, Alt жалтару, 1–2 дағдылар → "
                                   "олжа → I мәзірі (жабдық, дағдылар) → Esc үзіліс → Жарық → бас жау."),
    ("Үлгілер (2–3 мин): ", "6–14 слайдтар: әрқайсысында UML + «не үшін» деген бір сөйлем."),
    ("Тестілеу (30 с): ", "«Автотест аралды өзі шамамен екі минутта өтіп, скриншоттар түсіреді»."),
    ("Финал: ", "«Жаңа аралдар, дағдылар мен стихиялар бөлек кластар ретінде қосылады — архитектура мұны мүмкін етеді»."),
])

h("2. Үлгілер қарапайым тілмен")
pats = [
    ("Singleton (Жалғыз нұсқа)", "бүкіл ойынға бір объект.",
     "FSoraItemDatabase::Get() — заттар базасы; USoraQuestSubsystem — сюжет.",
     "Екі заттар базасы немесе екі квест менеджері болмауы үшін."),
    ("Facade (Фасад)", "күрделі жүйенің орнына қарапайым «батырма».",
     "USoraGameFacade: NewGame, ContinueGame, SaveGame, HasSave…",
     "Мәзір сақтау мен квесттердің қалай құрылғанын білмейді."),
    ("Command (Команда)", "әрекет = объект.",
     "USoraCommand_LightAttack, _Dodge, _Skill… + USoraCommandInvoker.",
     "Енгізу буфері: жалтару кезінде басылған соққы одан кейін орындалады."),
    ("State (Күй)", "әр мінез-құлық — жеке класс.",
     "USoraEnemyState_Idle / Chase / Attack / Stagger / Dead.",
     "Үлкен switch орнына; жаңа күй — жаңа класс."),
    ("Strategy (Стратегия)", "бір-бірін алмастыратын алгоритмдер.",
     "USoraSkill: KazeGiri, Tsumuji, Kyushu, KageNoHoko — әрқайсысының өз Execute() әдісі бар.",
     "Дағдылар компоненті кулдаунды тексереді, ал дағдының не істейтінін стратегия шешеді."),
    ("Observer (Бақылаушы)", "оқиғаларға жазылу.",
     "OnHealthChanged, OnLevelUp, OnDeath, OnItemAdded, OnQuestChanged делегаттары.",
     "HUD пен сақтау өздері әрекет етеді, сипаттамалар олар туралы білмейді."),
    ("Abstract Factory (Абстрактілі фабрика)", "объектілердің тұтас отбасын жасайтын фабрика.",
     "ISoraEnemyFactory → FKazemuraEnemyFactory, FRaimeiEnemyFactory (қатардағы, элита, бас жау).",
     "Жаңа арал = жаңа фабрика, квесттер өзгермейді. Демо: -SoraIsland=2."),
    ("Prototype (Прототип)", "жаңа объект = үлгінің көшірмесі.",
     "FSoraItemDatabase::Clone / RollDrop — үлгінің көшірмесі + сиректік.",
     "9 үлгіден жүздеген әртүрлі зат шығады."),
    ("Bridge (Көпір)", "сілтеме арқылы байланысқан екі тәуелсіз иерархия.",
     "USoraWeapon (катана, одати, танто) → USoraElement (жел, көлеңке, ай).",
     "9 класс емес, 6 кластан 3 × 3 = 9 нұсқа."),
]
for name, simple, where, why in pats:
    h(name, 2)
    para([("Қарапайым: ", True), (simple, False)])
    para([("Кодта: ", True), (where, False)])
    para([("Не үшін: ", True), (why, False)])

h("3. Оқытушының сұрақтары және жауаптар")
qa = [
    ("Strategy мен State-тің айырмашылығы неде?",
     "Strategy-ді сырттан таңдайды (ойыншы дағды пернесін басады), стратегиялар бір-бірін білмейді. "
     "State іштен өзі ауысады: Қуу күйі өзі Шабуылға өтуді шешеді."),
    ("Bridge пен Strategy-дің айырмашылығы неде?",
     "Bridge-те екі иерархия тәуелсіз дамып, үйлеседі (қару мен стихия). "
     "Strategy-де алгоритмдердің бір иерархиясы контекске қойылады."),
    ("Unreal-да static Instance жоқ болса, Singleton қайда?",
     "FSoraItemDatabase — классикалық: жабық конструктор + static Get(). "
     "USoraQuestSubsystem — әлемнің ішкі жүйесі: қозғалтқыш әлемге бір дана болатынына кепілдік береді."),
    ("Функцияны жай шақырудың орнына неге Command?",
     "Команданы кейінге қалдыруға (енгізу буфері), тарихқа жазуға, кез келген пернеге немесе геймпад батырмасына байлауға болады."),
    ("Жауды SpawnActor арқылы жасауға болса, Abstract Factory не үшін?",
     "Квест коды нақты кластарды білмеуі үшін. Квест «қатардағы жауды» сұрайды, ал кімді, қандай түспен, қандай жылдамдықпен "
     "жасауды арал фабрикасы шешеді. 2-арал квесттерді өзгертпей жұмыс істейді."),
    ("Неге Observer делегаттар арқылы?",
     "Бұл Unreal-дың кірістірілген механизмі (DYNAMIC_MULTICAST_DELEGATE). Сипаттамалар компоненті оқиғаны таратады, "
     "ал HUD, сақтау және квесттер оған жазылады."),
    ("Анимациялар Animation Blueprint-сіз қалай жасалған?",
     "Өзімнің USoraAnimInstance класым және C++ тіліндегі FAnimInstanceProxy проксиі: ол тыныштық/қадам/жүгіруді "
     "жылдамдыққа қарай өзі араластырып, үстінен соққылар қабатын қосады. Кейіпкер мен анимациялар — Mixamo-дан тегін."),
    ("Бәрі жұмыс істейтінін қалай тексердіңіз?",
     "Автотест: ойын -SoraAutoTest параметрімен іске қосылып, аралды өзі өтеді, скриншоттар түсіреді, нәтижені логқа жазады."),
    ("Ең қиыны не болды?",
     "C++ тіліндегі өз анимация жүйесі және суретті ойдағыдай ету — мысалы, ағаштар неге сұр болғанын іздеу: "
     "материалдарда жаппай салуға арналған бір жалауша қойылмаған екен."),
]
for q, a in qa:
    para([("С: " + q, True)])
    para([("Ж: ", True), (a, False)])

h("4. Басқару (көрсету үшін)")
bl(["WASD — қозғалыс, тінтуір — камера", "ТСБ — соққы (комбо), ТОБ — ауыр соққы", "Alt / C — жалтару, Shift — жүгіру",
    "Tab — нысананы ұстау", "1–4 — дағдылар", "E — сөйлесу / әрі қарай", "Q — емдеу", "I — кейіпкер мәзірі",
    "Esc / P — үзіліс (графика, дыбыс, FPS)", "Unreal-сыз іске қосу: Build\\Windows\\SoraNoSekai.exe"])

doc.save(OUT)
print("saved", OUT)
