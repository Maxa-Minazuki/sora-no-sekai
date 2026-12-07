"""Генератор UML-диаграмм классов для отчёта RANK E (matplotlib, без внешних программ)."""
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Rectangle

OUT = os.path.join(os.path.dirname(__file__), "..", "uml")
os.makedirs(OUT, exist_ok=True)

LINE_H = 1.55
TITLE_H = 2.4
FONT = "DejaVu Sans"
MONO = "DejaVu Sans Mono"


class Box:
    def __init__(self, name, x, y, w=22, stereo=None, attrs=(), methods=(), color="#3b82f6", note=None):
        self.name, self.x, self.y, self.w = name, x, y, w
        self.stereo, self.attrs, self.methods = stereo, list(attrs), list(methods)
        self.color, self.note = color, note
        self.h = TITLE_H + (0.8 if stereo else 0) + max(1, len(self.attrs)) * LINE_H * 0.82 + max(1, len(self.methods)) * LINE_H * 0.82 + 1.2

    @property
    def cx(self):
        return self.x + self.w / 2

    @property
    def cy(self):
        return self.y - self.h / 2

    def edge(self, tx, ty):
        dx, dy = tx - self.cx, ty - self.cy
        if dx == 0 and dy == 0:
            return self.cx, self.cy
        hw, hh = self.w / 2, self.h / 2
        t = min(hw / abs(dx) if dx else 1e9, hh / abs(dy) if dy else 1e9)
        return self.cx + dx * t, self.cy + dy * t

    def draw(self, ax):
        head = TITLE_H + (0.8 if self.stereo else 0)
        ax.add_patch(FancyBboxPatch((self.x, self.y - self.h), self.w, self.h, boxstyle="round,pad=0,rounding_size=0.6",
                                    fc="white", ec="#1f2937", lw=1.4, zorder=3))
        ax.add_patch(Rectangle((self.x, self.y - head), self.w, head, fc=self.color, ec="#1f2937", lw=1.4, zorder=4))
        ty = self.y - 0.9
        if self.stereo:
            ax.text(self.cx, ty, f"«{self.stereo}»", ha="center", va="center", fontsize=8.5, color="white", style="italic", family=FONT, zorder=5)
            ty -= 1.1
        ax.text(self.cx, ty - 0.2, self.name, ha="center", va="center", fontsize=11, weight="bold", color="white", family=FONT, zorder=5)
        y = self.y - head - 0.9
        for a in self.attrs or [""]:
            ax.text(self.x + 0.8, y, a, ha="left", va="center", fontsize=8.2, family=MONO, color="#111827", zorder=5)
            y -= LINE_H * 0.82
        y -= 0.2
        ax.plot([self.x, self.x + self.w], [y + 0.55, y + 0.55], color="#9ca3af", lw=0.8, zorder=5)
        y -= 0.4
        for m in self.methods or [""]:
            ax.text(self.x + 0.8, y, m, ha="left", va="center", fontsize=8.2, family=MONO, color="#1e3a8a", zorder=5)
            y -= LINE_H * 0.82


def link(ax, a, b, kind="assoc", label=None):
    x1, y1 = a.edge(b.cx, b.cy)
    x2, y2 = b.edge(a.cx, a.cy)
    style = {"inherit": ("-|>", "solid"), "realize": ("-|>", (0, (5, 3))), "assoc": ("->", "solid"),
             "depend": ("->", (0, (5, 3))), "create": ("->", (0, (2, 2)))}[kind]
    arrow = FancyArrowPatch((x1, y1), (x2, y2), arrowstyle=style[0], mutation_scale=18, lw=1.3,
                            linestyle=style[1], color="#374151", fc="white" if kind in ("inherit", "realize") else "#374151", zorder=2)
    ax.add_patch(arrow)
    if label:
        ax.text((x1 + x2) / 2, (y1 + y2) / 2 + 0.6, label, ha="center", va="bottom", fontsize=8, color="#4b5563",
                family=FONT, style="italic", zorder=6, bbox=dict(fc="white", ec="none", alpha=0.85, pad=0.5))


def tree(ax, parent, children, kind="inherit"):
    """Стрелки "деревом": от детей вверх к общей шине, от шины одна стрелка к родителю."""
    ls = "solid" if kind == "inherit" else (0, (5, 3))
    top = max(ch.y for ch in children)
    bottom = parent.y - parent.h
    bus = top + (bottom - top) * 0.45
    xs = [ch.cx for ch in children]
    for ch in children:
        ax.plot([ch.cx, ch.cx], [ch.y, bus], color="#374151", lw=1.3, linestyle=ls, zorder=2)
    ax.plot([min(xs + [parent.cx]), max(xs + [parent.cx])], [bus, bus], color="#374151", lw=1.3, linestyle=ls, zorder=2)
    ax.add_patch(FancyArrowPatch((parent.cx, bus), (parent.cx, bottom), arrowstyle="-|>", mutation_scale=20, lw=1.3,
                                 linestyle=ls, color="#374151", fc="white", zorder=2))


def diagram(fname, title, subtitle, boxes, links, size=(16, 10.5), xlim=(0, 100), ylim=(0, 67), trees=()):
    fig, ax = plt.subplots(figsize=size, dpi=130)
    ax.set_xlim(*xlim)
    ax.set_ylim(*ylim)
    ax.axis("off")
    fig.patch.set_facecolor("#f8fafc")
    ax.text(xlim[0] + 1, ylim[1] - 1.2, title, fontsize=19, weight="bold", family=FONT, va="top", color="#0f172a")
    ax.text(xlim[0] + 1, ylim[1] - 4.6, subtitle, fontsize=11, family=FONT, va="top", color="#475569")
    for l in links:
        link(ax, *l)
    for parent, children, kind in trees:
        tree(ax, parent, children, kind)
    for b in boxes:
        b.draw(ax)
    fig.savefig(os.path.join(OUT, fname), bbox_inches="tight", facecolor=fig.get_facecolor())
    plt.close(fig)
    print("saved", fname)


# ======================= 0. АРХИТЕКТУРА =======================
C = "#334155"
mods = [
    ("Characters", ["SoraCharacterBase", "PlayerCharacter (Кайто)", "EnemyCharacter / Boss", "NPC (Сайго)"], 1, 58),
    ("Components", ["AttributeComponent", "CombatComponent", "SkillComponent", "InventoryComponent"], 26, 58),
    ("Gameplay", ["Skills (Strategy)", "Weapon x Element (Bridge)", "Items DB (Prototype)", "Commands (Command)"], 51, 58),
    ("World / AI", ["QuestSubsystem (Singleton)", "EnemyFactory (Abstract F.)", "EnemyState (State)", "Rift, LootPickup"], 76, 58),
    ("UI / Core", ["SoraHUD (Canvas)", "GameFacade (Facade)", "SaveGame", "AutoTest"], 13, 30),
    ("Animation / FX", ["SoraAnimInstance (C++)", "SoraFXActor", "M_AnimePost (шейдер)", "Python-скрипты уровня"], 51, 30),
]
boxes = [Box(n, x, y, 23, "модуль", items, [], C) for n, items, x, y in mods]
diagram("00_architecture.png", "Архитектура проекта",
        "Unreal Engine 5.8, C++. Модули общаются через события (Observer), фасад и фабрики — без жёстких связей.",
        boxes, [(boxes[0], boxes[1], "assoc", "состоят из"), (boxes[1], boxes[2], "depend", "используют"),
                (boxes[2], boxes[3], "depend"), (boxes[4], boxes[3], "depend", "через фасад"),
                (boxes[5], boxes[0], "depend", "анимирует")])

# ======================= 1. SINGLETON =======================
C = "#d97706"
db = Box("FSoraItemDatabase", 2, 58, 34, "singleton", ["- Prototypes : TMap<FName, FSoraItem>", "- FSoraItemDatabase()  // private"],
         ["+ static Get() : const FSoraItemDatabase&", "+ Clone(id) : FSoraItem", "+ RollDrop(level) : FSoraItem"], C)
qs = Box("USoraQuestSubsystem", 52, 58, 36, "singleton (UWorldSubsystem)", ["- Steps : TArray<FSoraQuestStep>", "- StepIndex, Progress"],
         ["+ static Get(world) : USoraQuestSubsystem*", "+ Talk() : TArray<DialogueLine>", "+ NotifyEnemyKilled(enemy)"], C)
users = [Box(n, 1 + i * 25, 24, 23, "клиент", [], [m], "#475569") for i, (n, m) in enumerate([
    ("ASoraEnemyCharacter", "Get()->NotifyEnemyKilled()"), ("ASoraLootPickup", "Get().RollDrop()"),
    ("ASoraPlayerCharacter", "Get()->Talk()"), ("USoraGameFacade", "Get()->GetObjectiveText()")])]
diagram("01_singleton.png", "Singleton (Одиночка)",
        "База предметов и менеджер сюжета существуют в одном экземпляре; доступ — через статический Get().",
        [db, qs] + users, [(users[0], qs, "depend"), (users[1], db, "depend"), (users[2], qs, "depend"), (users[3], qs, "depend")])

# ======================= 2. FACADE =======================
C = "#059669"
cl = [Box(n, 1, 58 - i * 15, 22, "клиент", [], [m], "#475569") for i, (n, m) in enumerate([
    ("Титульный экран", "Новая игра / Продолжить"), ("ASoraHUD", "трекер задания"), ("ASoraPlayerCharacter", "автосохранение")])]
fac = Box("USoraGameFacade", 34, 58, 30, "фасад", [],
          ["+ NewGame(hero)", "+ ContinueGame(hero) : bool", "+ SaveGame(hero)", "+ HasSave() : bool",
           "+ GetObjectiveText() : FString", "+ GetIslandName() : FString", "+ ShowBanner(...)", "+ QuitGame()"], C)
subs = [Box(n, 74, 60 - i * 14, 25, "подсистема", [], [m], "#64748b") for i, (n, m) in enumerate([
    ("USoraSaveGame", "SaveFrom / LoadInto / Delete"), ("USoraQuestSubsystem", "SetStep / GetObjectiveText"),
    ("ISoraEnemyFactory", "ForIsland().GetIslandName()"), ("ASoraHUD", "ShowBanner()")])]
diagram("02_facade.png", "Facade (Фасад)",
        "Меню и интерфейс зовут 8 простых методов. Сохранения, квесты, фабрики и HUD спрятаны за фасадом.",
        cl + [fac] + subs, [(c, fac, "depend") for c in cl] + [(fac, s, "assoc") for s in subs])

# ======================= 3. COMMAND =======================
C = "#ea580c"
icmd = Box("USoraCommand", 36, 58, 28, "abstract", [], ["+ Execute(hero) : bool", "+ GetName() : FString", "+ IsBufferable() : bool"], C)
inv = Box("USoraCommandInvoker", 1, 58, 30, "invoker", ["- Buffered : USoraCommand*", "- History : TArray<FString>", "+ BufferWindow = 0.3 s"],
          ["+ Run(cmd, hero, now)", "+ Tick(hero, now)  // повтор буфера"], C)
inp = Box("Enhanced Input", 1, 44.5, 25, "клиент", [], ["ЛКМ -> CmdLight", "Alt -> CmdDodge", "1-4 -> CmdSkills[i]"], "#475569")
cmds = [Box(n, 1 + i * 16.5, 16, 15.5, None, [], [m], C) for i, (n, m) in enumerate([
    ("LightAttack", "LightAttack()"), ("HeavyAttack", "HeavyAttack()"), ("Dodge", "Dodge()"),
    ("Skill", "UseSkill(Slot)"), ("Interact", "Interact()"), ("QuickHeal", "QuickHeal()")])]
recv = Box("ASoraPlayerCharacter", 70, 58, 28, "получатель", [], ["+ LightAttack() : bool", "+ Dodge() : bool", "+ UseSkill(i) : bool"], "#475569")
diagram("03_command.png", "Command (Команда)",
        "Каждое нажатие — объект-команда. Если герой занят (уворот), команда попадает в буфер и выполнится через мгновение.",
        [icmd, inv, inp, recv] + cmds, [(inp, inv, "depend", "Run(cmd)"), (inv, icmd, "assoc"), (icmd, recv, "depend", "Execute -> действие")],
        trees=[(icmd, cmds, "inherit")])

# ======================= 4. STATE =======================
C = "#0284c7"
enemy = Box("ASoraEnemyCharacter", 1, 58, 34, "контекст", ["- States : TMap<Enum, USoraEnemyState*>", "- State, StateTime, Target"],
            ["+ SetState(new)  // Exit -> Enter", "+ Tick(dt) -> CurrentState()->Tick()", "# TrySpecialAttack()  // крючок босса"], C)
ist = Box("USoraEnemyState", 56, 58, 28, "abstract", [], ["+ Enter(enemy)", "+ Tick(enemy, dt)", "+ Exit(enemy)"], C)
states = [Box(n, 1 + i * 20, 24, 18.5, None, [], [m], C) for i, (n, m) in enumerate([
    ("Idle (Покой)", "заметил -> Chase"), ("Chase (Погоня)", "рядом -> Attack"), ("Attack (Атака)", "удар -> Chase"),
    ("Stagger (Оглушение)", "время -> Chase"), ("Dead (Повержен)", "—")])]
diagram("04_state.png", "State (Состояние)",
        "ИИ врага — набор классов-состояний. Враг не знает логику поведения, он только вызывает текущее состояние.",
        [enemy, ist] + states, [(enemy, ist, "assoc", "текущее")], trees=[(ist, states, "inherit")])

# ======================= 5. OBSERVER =======================
C = "#db2777"
subj = Box("USoraAttributeComponent", 34, 60, 32, "издатель", ["+ OnHealthChanged", "+ OnStaminaChanged", "+ OnLevelUp", "+ OnDeath"],
           ["+ ApplyDamage(n) -> Broadcast", "+ AddExperience(n) -> Broadcast"], C)
pubs = [Box(n, 1, 58 - i * 16, 26, "издатель", [e], [], C) for i, (n, e) in enumerate([
    ("USoraCombatComponent", "+ OnHitLanded"), ("USoraInventoryComponent", "+ OnItemAdded"), ("USoraQuestSubsystem", "+ OnQuestChanged")])]
obs = [Box(n, 74, 60 - i * 12.5, 25, "подписчик", [], [m], "#475569") for i, (n, m) in enumerate([
    ("ASoraHUD", "полоски, тосты, баннер"), ("ASoraCharacterBase", "вспышка, смерть"), ("USoraSkillComponent", "шкала Поглощения"),
    ("ASoraEnemyCharacter", "стойкость, оглушение"), ("ASoraPlayerCharacter", "автосохранение")])]
diagram("05_observer.png", "Observer (Наблюдатель)",
        "Делегаты Unreal (DYNAMIC_MULTICAST_DELEGATE): системы подписываются на события и не опрашивают друг друга.",
        [subj] + pubs + obs, [(subj, obs[0], "depend"), (subj, obs[1], "depend"), (subj, obs[3], "depend"), (subj, obs[4], "depend"),
                              (pubs[0], obs[2], "depend"), (pubs[1], obs[0], "depend"), (pubs[2], obs[4], "depend")])

# ======================= 6. ABSTRACT FACTORY =======================
C = "#0d9488"
client = Box("USoraQuestSubsystem", 1, 58, 25, "клиент", ["+ IslandIndex"], ["SpawnKageWave()", "SpawnBoss()"], "#475569")
iface = Box("ISoraEnemyFactory", 34, 58, 30, "interface", [], ["+ CreateGrunt(world, loc)", "+ CreateElite(world, loc)", "+ CreateBoss(world, loc)",
                                                               "+ static ForIsland(i)"], C)
boss = Box("ASoraBossCharacter", 72, 58, 26, "клиент", [], ["SummonKage() -> CreateGrunt"], "#475569")
facts = [Box(n, 6 + i * 48, 30, 40, None, [], m, C) for i, (n, m) in enumerate([
    ("FKazemuraEnemyFactory (остров 1)", ["Grunt: Кагэ (тень)", "Elite: Кагэ-самурай", "Boss: Цукиёми-но Кагэ"]),
    ("FRaimeiEnemyFactory (остров 2)", ["Grunt: Райкагэ (быстрый)", "Elite: Громовой они", "Boss: Хаягами"])])]
diagram("06_abstract_factory.png", "Abstract Factory (Абстрактная фабрика)",
        "У каждого острова своё семейство врагов. Квест просит «рядового» — фабрика острова решает, кого создать.",
        [client, iface, boss] + facts, [(client, iface, "depend"), (boss, iface, "depend")], trees=[(iface, facts, "realize")])

# ======================= 7. PROTOTYPE =======================
C = "#ca8a04"
reg = Box("FSoraItemDatabase", 1, 58, 32, "реестр прототипов", ["- Prototypes : TMap<FName, FSoraItem>", "katana_kaze, odachi_raimei,", "haori_sora, omamori_kaze, onigiri ..."],
          ["+ Clone(id) : FSoraItem   // точная копия", "+ RollDrop(level) : FSoraItem"], C)
tpl = Box("FSoraItem", 56, 58, 30, "прототип", ["+ Name, Slot, Rarity", "+ Attack, Defense, MaxHealth, Heal"], ["+ StatsText()"], C)
copy = Box("Копия при выпадении", 56, 32, 36, None, ["1. копия шаблона", "2. бросок редкости: Обычный...Легендарный", "3. статы x редкость x уровень врага"], [], C)
users = [Box(n, 1, 26 - i * 13, 30, "клиент", [], [m], "#475569") for i, (n, m) in enumerate([
    ("ASoraEnemyCharacter", "смерть -> RollDrop()"), ("ASoraPlayerCharacter", "стартовый набор -> Clone()")])]
diagram("07_prototype.png", "Prototype (Прототип)",
        "Новые предметы не строятся с нуля: копируется шаблон и меняются поля копии. Шаблон остаётся нетронутым.",
        [reg, tpl, copy] + users, [(reg, tpl, "assoc", "хранит"), (tpl, copy, "create", "клон"), (users[0], reg, "depend"), (users[1], reg, "depend")])

# ======================= 8. BRIDGE =======================
C = "#4f46e5"
abs_ = Box("USoraWeapon", 2, 58, 32, "абстракция: КАК бьёт", ["# Element : USoraElement*  <- мост"],
           ["+ GetDamageMultiplier()", "+ GetReachMultiplier()", "+ GetSpeedMultiplier()", "+ OnHit(...) -> Element"], C)
imp = Box("USoraElement", 60, 58, 36, "реализация: ЧТО при попадании", [], ["+ GetColor()", "+ ApplyHitEffect(attacker, target, dmg)"], C)
forms = [Box(n, 1 + i * 14, 30, 13, None, [], [m], C) for i, (n, m) in enumerate([("Katana", "x1.0"), ("Odachi", "урон x1.35"), ("Tanto", "скор. x1.3")])]
elems = [Box(n, 55 + i * 15, 30, 14, None, [], [m], C) for i, (n, m) in enumerate([("Wind", "отбрасывает"), ("Shadow", "+Поглощение"), ("Moon", "эхо-удар")])]
combo = Box("3 оружия x 3 стихии = 9 вариантов из 6 классов", 20, 12, 60, None,
            ["Катана Кадзэ = Katana x Wind     Одати Раймэй = Odachi x Moon", "Танто Ёру = Tanto x Shadow   (и любые новые сочетания)"], [], "#475569")
diagram("08_bridge.png", "Bridge (Мост)",
        "Тип оружия и стихия развиваются независимо. Оружие хранит ссылку на стихию и делегирует ей эффект попадания.",
        [abs_, imp, combo] + forms + elems, [(abs_, imp, "assoc", "Element")],
        trees=[(abs_, forms, "inherit"), (imp, elems, "inherit")])

# ======================= 9. STRATEGY =======================
C = "#7c3aed"
ctx = Box("USoraSkillComponent", 1, 58, 32, "контекст", ["- Skills : TArray<USoraSkill*>", "- ReadyTime[], Absorb"],
          ["+ TryActivate(slot) : bool", "   проверки -> Skill->Execute()", "+ UpgradeSkill(slot)"], C)
strat = Box("USoraSkill", 56, 58, 32, "стратегия (abstract)", ["+ Cooldown, StaminaCost, Rank"], ["+ Execute(user, skills) = 0", "+ Power() : float"], C)
skills = [Box(n, 1 + i * 25, 26, 23, None, [], [m], C) for i, (n, m) in enumerate([
    ("KazeGiri", "рывок ветра"), ("Tsumuji", "вихрь x3"), ("Kyushu", "лечение + бафф"), ("KageNoHoko", "взрыв тьмы")])]
diagram("09_strategy.png", "Strategy (Стратегия)",
        "Компонент навыков не знает, что делает навык: он проверяет кулдаун и цену и вызывает Execute() у объекта-стратегии.",
        [ctx, strat] + skills, [(ctx, strat, "assoc", "слоты 1-4")], trees=[(strat, skills, "inherit")])
