"""Генерирует презентацию RANK E (.pptx) в тёмном стиле игры."""
import os
from pptx import Presentation
from pptx.util import Inches, Pt, Emu
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SHOTS = os.path.join(ROOT, "screenshots")
UML = os.path.join(ROOT, "uml")
OUT = os.path.join(ROOT, "Презентация_Sora_no_Sekai.pptx")

BG = RGBColor(0x07, 0x0B, 0x16)
PANEL = RGBColor(0x10, 0x18, 0x2C)
BLUE = RGBColor(0x59, 0xC7, 0xFF)
WHITE = RGBColor(0xF1, 0xF5, 0xF9)
GREY = RGBColor(0x94, 0xA3, 0xB8)
FONT = "Segoe UI"

prs = Presentation()
prs.slide_width, prs.slide_height = Inches(13.333), Inches(7.5)
W, H = prs.slide_width, prs.slide_height
BLANK = prs.slide_layouts[6]


def rect(slide, x, y, w, h, color, transparency=None):
    s = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, x, y, w, h)
    s.fill.solid()
    s.fill.fore_color.rgb = color
    s.line.fill.background()
    if transparency is not None:
        from pptx.oxml.ns import qn
        alpha = s.fill._xPr.find(qn("a:solidFill"))[0]
        el = alpha.makeelement(qn("a:alpha"), {"val": str(int((1 - transparency) * 100000))})
        alpha.append(el)
    return s


def text(slide, x, y, w, h, content, size=20, color=WHITE, bold=False, align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP):
    tb = slide.shapes.add_textbox(x, y, w, h)
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    lines = content if isinstance(content, list) else [content]
    for i, line in enumerate(lines):
        par = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        par.alignment = align
        if isinstance(line, tuple):
            line, lsize, lcolor, lbold = line
        else:
            lsize, lcolor, lbold = size, color, bold
        run = par.add_run()
        run.text = line
        run.font.size = Pt(lsize)
        run.font.color.rgb = lcolor
        run.font.bold = lbold
        run.font.name = FONT
        par.space_after = Pt(6)
    return tb


def base(title=None, subtitle=None, num=None):
    s = prs.slides.add_slide(BLANK)
    rect(s, 0, 0, W, H, BG)
    rect(s, 0, 0, Inches(0.12), H, BLUE)
    if title:
        text(s, Inches(0.55), Inches(0.35), Inches(12), Inches(0.8), title, 32, WHITE, True)
    if subtitle:
        text(s, Inches(0.57), Inches(1.05), Inches(12), Inches(0.5), subtitle, 16, BLUE)
    if num:
        text(s, Inches(12.3), Inches(7.0), Inches(0.9), Inches(0.4), str(num), 12, GREY, align=PP_ALIGN.RIGHT)
    return s


def pic(slide, path, x, y, w=None, h=None):
    if os.path.exists(path):
        return slide.shapes.add_picture(path, x, y, w, h)


def bullets(slide, x, y, w, h, items, size=18):
    lines = []
    for it in items:
        lines.append(("•  " + it, size, WHITE, False))
    return text(slide, x, y, w, h, lines)



n = 0
# 1. Титул
s = prs.slides.add_slide(BLANK)
pic(s, os.path.join(SHOTS, "01_title.png"), 0, 0, W, H)
rect(s, 0, 0, Inches(8.9), H, BG, transparency=0.1)
text(s, Inches(0.7), Inches(0.9), Inches(7), Inches(0.6), "空の世界", 26, BLUE)
text(s, Inches(0.7), Inches(1.5), Inches(7), Inches(1.4), "СОРА НО СЭКАЙ", 60, WHITE, True)
text(s, Inches(0.75), Inches(2.8), Inches(7), Inches(0.7), "РАСКОЛОТОЕ НЕБО", 30, BLUE, True)
text(s, Inches(0.75), Inches(3.7), Inches(6.6), Inches(1.4),
     ["Action RPG · Unreal Engine 5.8 · C++", "9 паттернов проектирования"], 20, WHITE)
text(s, Inches(0.75), Inches(6.3), Inches(6.5), Inches(0.9), ["Автор: ______________________"], 18, GREY)

# 2. Идея
n += 2
s = base("Идея и сюжет", "Мир парящих островов в аниме-стиле", n)
bullets(s, Inches(0.6), Inches(1.8), Inches(5.6), Inches(5), [
    "Острова Сора парят над бездной облаков",
    "Сто лет назад небо раскололось — из трещин лезут тени Кагэ",
    "Кайто Амэмия — изгнанный страж, его меч поглощает тьму",
    "Остров Кадзэмура: старейшина Сайго, волна Кагэ, Трещина неба",
    "Босс — Цукиёми-но Кагэ, владычица лунной тени",
])
pic(s, os.path.join(SHOTS, "03_dialogue.png"), Inches(6.5), Inches(1.8), Inches(6.4))

# 3. Геймплей
n += 1
s = base("Что умеет игра", "Полноценная action RPG, а не прототип", n)
bullets(s, Inches(0.6), Inches(1.7), Inches(5.4), Inches(5.4), [
    "Комбо, тяжёлый удар, уворот, захват цели",
    "Hit-stop, вспышки, тряска камеры, эффекты",
    "4 навыка + шкала «Поглощения»",
    "Уровни, очки навыков, ранги",
    "Лут 4 редкостей, снаряжение, меню",
    "Квесты, диалоги, босс с 2 фазами",
    "Титульный экран, пауза, настройки графики",
    "Музыка и звуки (синтезированы кодом)",
], 17)
pic(s, os.path.join(SHOTS, "03_dialogue.png"), Inches(6.2), Inches(1.6), Inches(3.4))
pic(s, os.path.join(SHOTS, "06_boss_phase2.png"), Inches(9.7), Inches(1.6), Inches(3.4))
pic(s, os.path.join(SHOTS, "10_menu.png"), Inches(6.2), Inches(3.65), Inches(3.4))
pic(s, os.path.join(SHOTS, "01_title.png"), Inches(9.7), Inches(3.65), Inches(3.4))
pic(s, os.path.join(SHOTS, "09_raimei_boss.png"), Inches(6.2), Inches(5.7), Inches(3.4))
pic(s, os.path.join(SHOTS, "04_wave.png"), Inches(9.7), Inches(5.7), Inches(3.4))

# 4. Технологии
n += 1
s = base("Технологии", "Unreal Engine 5.8 — логика полностью на C++", n)
stats = [("58", "C++ файлов"), ("~6 700", "строк кода"), ("9", "паттернов"), ("87", "3D-моделей мира")]
for i, (big, small) in enumerate(stats):
    x = Inches(0.6 + i * 3.15)
    rect(s, x, Inches(1.8), Inches(2.9), Inches(1.6), PANEL)
    text(s, x, Inches(1.85), Inches(2.9), Inches(0.9), big, 40, BLUE, True, PP_ALIGN.CENTER)
    text(s, x, Inches(2.75), Inches(2.9), Inches(0.5), small, 16, GREY, align=PP_ALIGN.CENTER)
bullets(s, Inches(0.6), Inches(3.8), Inches(12), Inches(3.4), [
    "Свой граф анимации на C++: смешивание покой / шаг / бег + слой ударов и навыков",
    "Аниме-шейдер на HLSL: контуры и мультяшные тени поверх освещения Lumen",
    "Интерфейс нарисован кодом: скошенные полоски, диалоги, меню, титульный экран",
    "Уровень и материалы собираются Python-скриптом в редакторе",
    "Мир из CC0-моделей Quaternius: сакуры, трава, тории, лепестки",
    "Автотест: игра сама проходит остров и делает скриншоты",
], 18)

# 5. Архитектура
n += 1
s = base("Архитектура", "Модули связаны через события, фасад и фабрики", n)
pic(s, os.path.join(UML, "00_architecture.png"), Inches(1.2), Inches(1.6), Inches(10.9))

# 6-14. Паттерны
patterns = [
    ("Singleton", "Одиночка", "01_singleton.png", ["База предметов: одна на игру, доступ через Get()",
                                                   "Менеджер сюжета: один на мир",
                                                   "Нет рассинхрона квестов и лута"]),
    ("Facade", "Фасад", "02_facade.png", ["8 простых методов: Новая игра, Продолжить, Сохранить…",
                                          "Меню не знает про слоты сохранений и квесты",
                                          "Подсистемы меняются — меню нет"]),
    ("Command", "Команда", "03_command.png", ["Каждое нажатие — объект-команда",
                                              "Буфер ввода 0,3 с: удар после уворота",
                                              "История выполненных команд"]),
    ("State", "Состояние", "04_state.png", ["ИИ врага: Покой, Погоня, Атака, Оглушение",
                                            "Enter / Tick / Exit в каждом классе",
                                            "Нет огромного switch"]),
    ("Strategy", "Стратегия", "09_strategy.png", ["4 навыка — 4 класса с Execute()",
                                                  "Компонент проверяет кулдаун и цену",
                                                  "Новый навык = новый класс"]),
    ("Observer", "Наблюдатель", "05_observer.png", ["Делегаты: здоровье, уровень, смерть, лут, квест",
                                                    "HUD, сохранение, шкала Поглощения подписаны",
                                                    "Характеристики не знают про интерфейс"]),
    ("Abstract Factory", "Абстрактная фабрика", "06_abstract_factory.png", ["Семейство врагов для каждого острова",
                                                                           "Кадзэмура: Кагэ → Цукиёми",
                                                                           "Раймэй: Райкагэ → Хаягами"]),
    ("Prototype", "Прототип", "07_prototype.png", ["Лут = копия шаблона из базы",
                                                   "Бросок редкости на копии",
                                                   "9 шаблонов → сотни предметов"]),
    ("Bridge", "Мост", "08_bridge.png", ["Оружие: КАК бьёт (катана, одати, танто)",
                                         "Стихия: ЧТО при ударе (ветер, тень, луна)",
                                         "9 комбинаций из 6 классов"]),
]
for name, ru, uml, points in patterns:
    n += 1
    s = base(f"{name} — {ru}", None, n)
    pic(s, os.path.join(UML, uml), Inches(0.5), Inches(1.25), Inches(8.6))
    rect(s, Inches(9.35), Inches(1.4), Inches(3.6), Inches(5.6), PANEL)
    bullets(s, Inches(9.5), Inches(1.6), Inches(3.35), Inches(5.3), points, 16)

# 15. Вместе
n += 1
s = base("Как паттерны работают вместе", "Один удар по врагу проходит через 7 паттернов", n)
chain = [("Command", "ЛКМ → команда удара"), ("Bridge", "катана × ветер"), ("Observer", "здоровье → HUD, вспышка"),
         ("State", "стойка сломана → оглушение"), ("Prototype", "смерть → клон предмета"),
         ("Singleton", "квест засчитал убийство"), ("Abstract Factory", "следующая волна острова"),
         ("Facade", "автосохранение")]
for i, (pname, what) in enumerate(chain):
    col, row = i % 4, i // 4
    x, y = Inches(0.6 + col * 3.15), Inches(1.9 + row * 2.4)
    rect(s, x, y, Inches(2.9), Inches(2.0), PANEL)
    text(s, x + Inches(0.15), y + Inches(0.2), Inches(2.6), Inches(0.6), f"{i + 1}. {pname}", 19, BLUE, True)
    text(s, x + Inches(0.15), y + Inches(0.9), Inches(2.6), Inches(1.0), what, 16, WHITE)

# 16. Тестирование
n += 1
s = base("Тестирование", "Автотест проходит остров без участия человека", n)
bullets(s, Inches(0.6), Inches(1.8), Inches(5.8), Inches(5), [
    "Запуск: игра с параметром -SoraAutoTest",
    "Титул → диалог → волна → Трещина → босс → меню",
    "Остров 1: ~55 секунд, задание выполнено",
    "Остров 2 (другая фабрика): пройден",
    "Скриншоты каждого этапа сохраняются",
    "Сборка C++: 0 ошибок",
], 18)
pic(s, os.path.join(SHOTS, "08_ending.png"), Inches(6.6), Inches(1.8), Inches(6.3))

# 17. Финал
n += 1
s = prs.slides.add_slide(BLANK)
pic(s, os.path.join(SHOTS, "01_title.png"), 0, 0, W, H)
rect(s, 0, 0, W, H, BG, transparency=0.35)
text(s, 0, Inches(2.6), W, Inches(1.2), "Спасибо за внимание!", 54, WHITE, True, PP_ALIGN.CENTER)
text(s, 0, Inches(3.9), W, Inches(0.8), "Сора но Сэкай: Расколотое небо", 24, BLUE, False, PP_ALIGN.CENTER)
text(s, 0, Inches(4.6), W, Inches(0.8), "Готов показать игру вживую и ответить на вопросы", 18, GREY, False, PP_ALIGN.CENTER)

prs.save(OUT)
print("saved", OUT, len(prs.slides._sldIdLst), "slides")
