"""Қазақша презентация (17 слайд). Безендіру көмекшілері slides.py-дан алынады."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
lines = open(os.path.join(HERE, "slides.py"), encoding="utf-8-sig").read().split("\n")
end = next(i for i, l in enumerate(lines) if l.strip() == "n = 0")
helpers = "\n".join(lines[:end]).replace('os.path.join(ROOT, "uml")', 'os.path.join(ROOT, "uml_kz")')
ns = {"__file__": os.path.join(HERE, "slides.py"), "__name__": "slides_kz"}
exec(compile(helpers, "slides_helpers", "exec"), ns)
globals().update({k: v for k, v in ns.items() if not k.startswith("__")})
OUT = os.path.join(ROOT, "Презентация_Sora_no_Sekai_KZ.pptx")

n = 0
# 1. Титул
s = prs.slides.add_slide(BLANK)
pic(s, os.path.join(SHOTS, "01_title.png"), 0, 0, W, H)
rect(s, 0, 0, Inches(8.9), H, BG, transparency=0.1)
text(s, Inches(0.7), Inches(0.9), Inches(7), Inches(0.6), "空の世界", 26, BLUE)
text(s, Inches(0.7), Inches(1.5), Inches(7.8), Inches(1.4), "СОРА НО СЭКАЙ", 60, WHITE, True)
text(s, Inches(0.75), Inches(2.8), Inches(7.8), Inches(0.7), "ЖАРЫЛҒАН АСПАН", 30, BLUE, True)
text(s, Inches(0.75), Inches(3.7), Inches(7.5), Inches(1.4),
     ["Экшен-RPG · Unreal Engine 5.8 · C++", "9 жобалау үлгісі"], 20, WHITE)
text(s, Inches(0.75), Inches(6.3), Inches(6.5), Inches(0.9), ["Автор: ______________________"], 18, GREY)

# 2. Идея
n += 2
s = base("Идея және сюжет", "Аниме стиліндегі қалқып жүрген аралдар әлемі", n)
bullets(s, Inches(0.6), Inches(1.8), Inches(5.6), Inches(5), [
    "Сора аралдары бұлттар тұңғиығының үстінде қалқып жүр",
    "Жүз жыл бұрын аспан жарылды — жарықтардан Кагэ көлеңкелері шығады",
    "Кайто Амэмия — қуылған күзетші, оның қылышы қараңғылықты сіңіреді",
    "Кадзэмура аралы: ақсақал Сайго, Кагэ толқыны, Аспан жарығы",
    "Бас жау — Цукиёми-но Кагэ, ай көлеңкесінің әміршісі",
])
pic(s, os.path.join(SHOTS, "03_dialogue.png"), Inches(6.5), Inches(1.8), Inches(6.4))

# 3. Ойын
n += 1
s = base("Ойын не істей алады", "Прототип емес, толыққанды экшен-RPG", n)
bullets(s, Inches(0.6), Inches(1.7), Inches(5.4), Inches(5.4), [
    "Комбо, ауыр соққы, жалтару, нысананы ұстау",
    "Сәтке тоқтау, жарқыл, камера дірілі, эффектілер",
    "4 дағды + «Сіңіру» шкаласы",
    "Деңгейлер, дағды ұпайлары, дәрежелер",
    "4 сиректіктегі олжа, жабдық, мәзір",
    "Квесттер, диалогтар, 2 фазалы бас жау",
    "Басты экран, үзіліс, графика баптаулары",
    "Музыка мен дыбыстар (кодпен синтезделген)",
], 17)
pic(s, os.path.join(SHOTS, "03_dialogue.png"), Inches(6.2), Inches(1.6), Inches(3.4))
pic(s, os.path.join(SHOTS, "06_boss_phase2.png"), Inches(9.7), Inches(1.6), Inches(3.4))
pic(s, os.path.join(SHOTS, "10_menu.png"), Inches(6.2), Inches(3.65), Inches(3.4))
pic(s, os.path.join(SHOTS, "01_title.png"), Inches(9.7), Inches(3.65), Inches(3.4))
pic(s, os.path.join(SHOTS, "09_raimei_boss.png"), Inches(6.2), Inches(5.7), Inches(3.4))
pic(s, os.path.join(SHOTS, "04_wave.png"), Inches(9.7), Inches(5.7), Inches(3.4))

# 4. Технологиялар
n += 1
s = base("Технологиялар", "Unreal Engine 5.8 — логика толығымен C++ тілінде", n)
stats = [("58", "C++ файл"), ("~6 700", "код жолы"), ("9", "үлгі"), ("87", "әлемнің 3D-моделі")]
for i, (big, small) in enumerate(stats):
    x = Inches(0.6 + i * 3.15)
    rect(s, x, Inches(1.8), Inches(2.9), Inches(1.6), PANEL)
    text(s, x, Inches(1.85), Inches(2.9), Inches(0.9), big, 40, BLUE, True, PP_ALIGN.CENTER)
    text(s, x, Inches(2.75), Inches(2.9), Inches(0.5), small, 16, GREY, align=PP_ALIGN.CENTER)
bullets(s, Inches(0.6), Inches(3.8), Inches(12), Inches(3.4), [
    "C++ тіліндегі өзіндік анимация графы: тыныштық / қадам / жүгіру + соққылар мен дағдылар қабаты",
    "HLSL тіліндегі аниме-шейдер: Lumen жарығының үстінен контурлар мен мультфильмдік көлеңкелер",
    "Quaternius CC0-модельдерінен әлем: сакуралар, шөп, тории, жапырақтар",
    "Деңгей мен материалдар редакторда Python-скриптпен құрастырылады",
    "Автотест: ойын аралды өзі өтіп, скриншоттар түсіреді",
], 18)

# 5. Архитектура
n += 1
s = base("Архитектура", "Модульдер оқиғалар, фасад және фабрикалар арқылы байланысқан", n)
pic(s, os.path.join(UML, "00_architecture.png"), Inches(1.2), Inches(1.6), Inches(10.9))

# 6-14. Үлгілер
patterns = [
    ("Singleton", "Жалғыз нұсқа", "01_singleton.png", ["Заттар базасы: ойынға біреу, Get() арқылы",
                                                       "Сюжет менеджері: әлемге біреу",
                                                       "Квест пен олжа сәйкессіздігі болмайды"]),
    ("Facade", "Фасад", "02_facade.png", ["8 қарапайым әдіс: Жаңа ойын, Жалғастыру, Сақтау…",
                                          "Мәзір сақтау мен квесттер туралы білмейді",
                                          "Ішкі жүйелер өзгереді — мәзір өзгермейді"]),
    ("Command", "Команда", "03_command.png", ["Әр басу — команда-объект",
                                              "0,3 с енгізу буфері: жалтарудан кейін соққы",
                                              "Орындалған командалар тарихы"]),
    ("State", "Күй", "04_state.png", ["Жау ЖИ-і: Тыныштық, Қуу, Шабуыл, Есеңгіреу",
                                      "Әр класта Enter / Tick / Exit",
                                      "Үлкен switch жоқ"]),
    ("Strategy", "Стратегия", "09_strategy.png", ["4 дағды — Execute() әдісі бар 4 класс",
                                                  "Компонент кулдаун мен бағаны тексереді",
                                                  "Жаңа дағды = жаңа класс"]),
    ("Observer", "Бақылаушы", "05_observer.png", ["Делегаттар: денсаулық, деңгей, өлім, олжа, квест",
                                                  "HUD, сақтау, Сіңіру шкаласы жазылған",
                                                  "Сипаттамалар интерфейсті білмейді"]),
    ("Abstract Factory", "Абстрактілі фабрика", "06_abstract_factory.png", ["Әр аралға өз жау отбасы",
                                                                           "Кадзэмура: Кагэ → Цукиёми",
                                                                           "Раймэй: Райкагэ → Хаягами"]),
    ("Prototype", "Прототип", "07_prototype.png", ["Олжа = базадағы үлгінің көшірмесі",
                                                   "Сиректік көшірмеде анықталады",
                                                   "9 үлгі → жүздеген зат"]),
    ("Bridge", "Көпір", "08_bridge.png", ["Қару: ҚАЛАЙ ұрады (катана, одати, танто)",
                                          "Стихия: соққыда НЕ болады (жел, көлеңке, ай)",
                                          "6 кластан 9 үйлесім"]),
]
for name, kz, uml, points in patterns:
    n += 1
    s = base(f"{name} — {kz}", None, n)
    pic(s, os.path.join(UML, uml), Inches(0.5), Inches(1.25), Inches(8.6))
    rect(s, Inches(9.35), Inches(1.4), Inches(3.6), Inches(5.6), PANEL)
    bullets(s, Inches(9.5), Inches(1.6), Inches(3.35), Inches(5.3), points, 16)

# 15. Бірге
n += 1
s = base("Үлгілер бірге қалай жұмыс істейді", "Жауға бір соққы 7 үлгіден өтеді", n)
chain = [("Command", "ТСБ → соққы командасы"), ("Bridge", "катана × жел"), ("Observer", "денсаулық → HUD, жарқыл"),
         ("State", "тұрыс бұзылды → есеңгіреу"), ("Prototype", "өлім → заттың клоны"),
         ("Singleton", "квест өлтіруді есептеді"), ("Abstract Factory", "аралдың келесі толқыны"),
         ("Facade", "автосақтау")]
for i, (pname, what) in enumerate(chain):
    col, row = i % 4, i // 4
    x, y = Inches(0.6 + col * 3.15), Inches(1.9 + row * 2.4)
    rect(s, x, y, Inches(2.9), Inches(2.0), PANEL)
    text(s, x + Inches(0.15), y + Inches(0.2), Inches(2.6), Inches(0.6), f"{i + 1}. {pname}", 19, BLUE, True)
    text(s, x + Inches(0.15), y + Inches(0.9), Inches(2.6), Inches(1.0), what, 16, WHITE)

# 16. Тестілеу
n += 1
s = base("Тестілеу", "Автотест аралды адамның қатысуынсыз өтеді", n)
bullets(s, Inches(0.6), Inches(1.8), Inches(5.8), Inches(5), [
    "Іске қосу: -SoraAutoTest параметрі бар ойын",
    "Басты экран → диалог → толқын → Жарық → бас жау → финал",
    "1-арал: ~2 минут, тапсырма орындалды",
    "2-арал (басқа фабрика): өтілді",
    "Әр кезеңнің скриншоттары сақталады",
    "Бөлек .exe — Unreal-сыз іске қосылады",
], 18)
pic(s, os.path.join(SHOTS, "08_ending.png"), Inches(6.6), Inches(1.8), Inches(6.3))

# 17. Финал
n += 1
s = prs.slides.add_slide(BLANK)
pic(s, os.path.join(SHOTS, "01_title.png"), 0, 0, W, H)
rect(s, 0, 0, W, H, BG, transparency=0.35)
text(s, 0, Inches(2.6), W, Inches(1.2), "Назарларыңызға рахмет!", 54, WHITE, True, PP_ALIGN.CENTER)
text(s, 0, Inches(3.9), W, Inches(0.8), "Сора но Сэкай: Жарылған аспан", 24, BLUE, False, PP_ALIGN.CENTER)
text(s, 0, Inches(4.6), W, Inches(0.8), "Ойынды тікелей көрсетуге және сұрақтарға жауап беруге дайынмын", 18, GREY, False, PP_ALIGN.CENTER)

prs.save(OUT)
print("saved", OUT, len(prs.slides._sldIdLst), "slides")
