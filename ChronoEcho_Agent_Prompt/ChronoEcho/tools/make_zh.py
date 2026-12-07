"""
產生繁體中文翻譯表 assets/lang/zh_TW.txt（離線工具，遊戲執行時不需要）。

用法：python tools/make_zh.py
翻譯直接寫在這個檔案裡（英文 → 中文）。遊戲在中文模式時，會用 tr() 查這張表（見 src/Lang.h）。
- 新增或修改遊戲文字後，在這裡補上對應的中文，再執行一次。
- 漏翻的句子遊戲會直接顯示英文，不會壞掉；tests/tests.cpp 會檢查 {} 數量是否一致。
"""
import os, re, glob
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

PAT = re.compile(r'"((?:[^"\\]|\\.)*)"')


def decode(s):
    return s.replace('\\"', '"').replace('\\n', '\n').replace('\\\\', '\\')


SRC = []
for f in glob.glob('src/*.cpp'):
    for line in open(f, encoding='utf-8'):
        for m in PAT.findall(line):
            SRC.append(decode(m))


def K(prefix):
    """從原始碼找出以 prefix 開頭的字串（保留原本的空白）"""
    hits = sorted({s for s in SRC if s.startswith(prefix)})
    assert len(hits) == 1, (prefix, hits)
    return hits[0]


def pad(label_zh, cols):
    """中文字算 2 格寬，補空白對齊"""
    w = sum(2 if ord(c) > 0x2E80 else 1 for c in label_zh)
    return label_zh + ' ' * max(1, cols - w)


T = {}


def add(en, zh):
    T[en] = zh


# ---------------- 名稱 ----------------
NAMES = {
    'Elder Iris': '艾莉絲長老', 'Kai': '凱', 'BOLT-7': 'BOLT-7', 'Mender': '修復者', 'Mina': '米娜',
    'Dr. Voss': '沃斯博士', 'Dorran': '多倫', 'The Watcher': '守望者', 'Chronos': '克洛諾斯',
}
for k, v in NAMES.items():
    add(k, v)

BOSSES = [('THE WARDEN', 'The Warden', '典獄長'), ('THE PARADOX', 'The Paradox', '悖論之眼'),
          ('THE FORGE WARDEN', 'The Forge Warden', '熔爐典獄長'), ('CHRONOS', 'Chronos', '克洛諾斯')]
for up, title, zh in BOSSES:
    add(up, zh)
    add(title, zh)
add('Iron Jailer of the Silent City', '寂靜之城的鋼鐵獄卒')
add('The Eye That Sees Two Timelines', '看穿兩條時間線之眼')
add('Rebuilt in Fire', '於烈火中重生')
add('Sovereign of the Shattered Hour', '破碎時刻的主宰')

WEAPONS = {'Ember Saber': '餘燼光劍', 'Pulse Repeater': '脈衝連射槍', 'Aeon Cleaver': '永劫巨刃'}
RELICS = {
    'Echo Battery': '殘影電池', 'Phantom Blade': '幻影之刃', 'Fractured Clock': '碎裂懷錶', 'Golden Circuit': '黃金迴路',
    'Phase Engine': '相位引擎', 'Bloodless Core': '無血之核', 'Quantum Lens': '量子透鏡', 'Resonance Crystal': '共鳴水晶',
    'Chrono Magnet': '時之磁石', 'Thorn Matrix': '荊棘矩陣', 'Rewind Heart': '倒轉之心', 'Overclock Coil': '超頻線圈',
}
ITEMS = {'Repair Kit': '修復包', 'Energy Cell': '能量電池', 'Chrono Tonic': '時之藥劑', 'Aegis Chip': '神盾晶片'}
for d in (WEAPONS, RELICS, ITEMS):
    for k, v in d.items():
        add(k, v)
for k, v in WEAPONS.items():
    add(k + '  [EQUIPPED]', v + '  [已裝備]')
    add('Weapon: ' + k + '  (press {})', '武器：' + v + '（按 {} 切換）')
for k, v in RELICS.items():
    add('Relic: ' + k, '遺物：' + v)
for k, v in ITEMS.items():
    add(k + ' x{}', v + ' x{}')

add('A three-strike combo. The final strike knocks foes back.', '三段連擊，最後一擊會把敵人擊退。')
add('Rapid ranged bolts. Weaker, but keeps you out of reach.', '快速連射的遠程光彈。威力較弱，但能和敵人保持距離。')
add('A slow, sweeping arc that shatters Bulwark shields.', '緩慢的大範圍橫掃，可以擊碎壁壘守衛的護盾。')
add('Your Echo replays its timeline a second time.', '殘影會把它的時間線再重播一次。')
add('Echo damage rises from 50% to 100%.', '殘影的傷害從 50% 提升到 100%。')
add('All skill cooldowns are 30% shorter.', '所有技能的冷卻時間縮短 30%。')
add('Perfect parries restore 15 extra Energy and 8 HP.', '完美格擋額外回復 15 點能量和 8 點生命。')
add('Dash twice in a row.', '可以連續衝刺兩次。')
add('Below 35% HP, your attacks hit 50% harder.', '生命低於 35% 時，攻擊傷害提高 50%。')
add('Pulse bolts fly 60% farther and pierce enemies.', '脈衝光彈射程增加 60%，並且能貫穿敵人。')
add('When you and your Echo strike the same foe within 0.4s, it detonates.', '你和殘影在 0.4 秒內打中同一個敵人時，會引發爆炸。')
add('Triple shard pickup radius and +25% shards.', '碎片吸取範圍變成三倍，獲得的碎片 +25%。')
add('Dashing through enemies damages them.', '衝刺穿過敵人時會對它們造成傷害。')
add('Once per area, a fatal blow rewinds you 3 seconds instead.', '每個區域一次：受到致命傷時，改為倒轉回 3 秒前。')
add('Shockwave costs 10 less Energy and charges your Rift.', '時空震盪少消耗 10 點能量，並且會累積裂解值。')
add('Restores 45 HP. Quick-use: H.', '回復 45 點生命。快捷鍵：H。')
add('Restores 60 Energy.', '回復 60 點能量。')
add('Resets all cooldowns and adds 50 Rift charge.', '重置所有冷卻時間，並增加 50 點裂解值。')
add('Become immune to all damage for 6 seconds.', '6 秒內免疫所有傷害。')
for en, zh in [('Common', '普通'), ('Rare', '稀有'), ('Epic', '史詩'), ('Legendary', '傳說')]:
    add(en, zh)
    add('Rarity: ' + en, '稀有度：' + zh)

ENEMIES = [
    ('Patrol Unit', '巡邏機', 'A city security drone still walking its old route. It charges anything that moves.', '仍在走著舊路線的城市保全機。會朝任何會動的東西衝過去。'),
    ('Stalker', '潛獵獸', 'A hunting beast warped by the Fracture. It tenses, then lunges in a straight line.', '被大斷裂扭曲的獵食野獸。蓄力之後會直線撲擊。'),
    ('Sentinel', '哨衛砲台', 'A turret on legs. It keeps its distance and fires three-round bursts.', '長了腳的砲台。會保持距離，一次射出三連發。'),
    ('Bulwark', '壁壘守衛', 'Heavy plating on the front, exposed circuitry behind. Flank it or break the shield.', '正面是厚重裝甲，背後的電路毫無防備。繞到側面，或打破它的護盾。'),
    ('Ticker', '滴答爆彈', 'An unstable blob of time-sludge. It rushes in and detonates.', '一團不穩定的時間淤泥。會衝過來自爆。'),
    ('Phantom', '幻影', 'It slips out of the present and reappears right behind you.', '它會溜出「現在」，再出現在你的正後方。'),
    ('Mender Drone', '修復無人機', 'A maintenance unit that keeps repairing its allies. Destroy it first.', '會不斷修理同伴的維修機。先把它打掉。'),
    ('Anomaly', '異常體', 'A tear in time given shape. Its orbs drag you into slow motion.', '具現化的時間裂縫。它的光球會讓你陷入慢動作。'),
]
for en, zh, den, dzh in ENEMIES:
    add(en, zh)
    add(den, dzh)
add('Volatile Barrel', '易爆桶')
add('Training Dummy', '訓練假人')
add('Shardling', '碎片小怪')

# ---------------- 戰鬥浮字、Boss ----------------
for en, zh in [('SHIELD RESTORED', '護盾恢復'), ('PHASE II', '第二階段'), ('PHASE III', '第三階段'),
               ('STAGGERED', '失衡'), ('SUMMON', '召喚'), ('DUPLICATE', '分身'), ('SHIELDED', '護盾中'),
               ('SHIELD BROKEN', '護盾破碎'), ('BLOCKED', '格擋'), ('RESONANCE', '共鳴'), ('PERFECT', '完美'),
               ('REWIND', '倒轉'), ('TIME RIFT', '時間裂解'), ('ECHO', '殘影'), ('LEVEL UP', '升級'),
               ('SEALED', '封鎖中'), ('SLOWED', '緩速'), ('AEGIS', '神盾'), ('RIFT', '裂解')]:
    add(en, zh)
add('Chronos raises the Hourglass Shield. Strike two pylons at once!', '克洛諾斯展開了沙漏護盾。同時攻擊兩根能量柱！')
add('"I will show you what an Echo truly is."', '「我會讓你看看，什麼才是真正的殘影。」')
add('Two timelines struck as one! Report back to Kai.', '兩條時間線合而為一！回去向凱報告吧。')
add('Not enough timeline', '時間線不足')

# ---------------- 對話 ----------------
D = [
    ("You're awake. Good. For a moment I feared the Fracture had taken you too.", '你醒了。太好了。有那麼一瞬間，我還以為大斷裂把你也帶走了。'),
    ('Where... is this?', '這裡……是哪裡？'),
    ('The Sanctuary. The last place in Aurelia where time still moves forward.', '這裡是庇護所。奧瑞莉亞最後一個時間還在前進的地方。'),
    ('When the Chrono Core shattered, the city broke into frozen hours. Our people are trapped inside them.', '時之核心碎裂之後，整座城市碎成了一段段凍結的時刻。我們的人就被困在裡面。'),
    ('That gauntlet on your arm is an Echo Gauntlet. It remembers the last five seconds of your life.', '你手臂上的是殘影手甲。它會記住你人生中最近的五秒鐘。'),
    ('Press E and your past self will step out of time and repeat everything you just did.', '按下 E，過去的你就會走出時間，把你剛才做過的一切重演一次。'),
    ('Two of you, one moment. That is how we break what Chronos has sealed.', '兩個你，同一個瞬間。這就是打破克洛諾斯封印的方法。'),
    ('Three Time Anchors hold the frozen hours in place. Restore them, and the way to the Core opens.', '三座時間錨把凍結的時刻固定在原地。修復它們，通往核心的路就會開啟。'),
    ('Start with the Silent City. The Time Gate behind me will take you there.', '先從寂靜之城開始吧。我身後的時間之門會帶你過去。'),
    ('And Mender... a courier named Mina went into the city before it froze. If she still lives, bring her home.', '還有，修復者……有個叫米娜的信差在城市凍結前進去了。如果她還活著，帶她回家。'),
    ("Speak with Kai before you go. He'll teach you how to fight beside your own Echo.", '出發前先去找凱聊聊。他會教你怎麼和自己的殘影並肩作戰。'),
    ('The Silent City waits beyond the Time Gate. The Warden guards its Anchor.', '寂靜之城就在時間之門的另一頭。典獄長守著那裡的時間錨。'),
    ('If two switches are too far apart for one person, remember: you are never truly alone.', '如果兩個開關離得太遠，一個人按不到，記住：你從來不是真正的孤身一人。'),
    ('The first Anchor hums again. I can feel the seconds returning.', '第一座時間錨又開始運轉了。我感覺得到，秒針正在回來。'),
    ('The Forbidden Lab is next. They built the Core there... and something still watches from inside.', '下一站是禁忌實驗室。核心就是在那裡造出來的……而且裡面還有東西在看著。'),
    ('They say its Eye guards itself with two shields. Strike both at the same time.', '聽說那隻眼睛用兩道護盾保護自己。兩邊要同時打。'),
    ('Two Anchors restored. The Molten Foundry is all that remains.', '兩座時間錨修復了。只剩下熔火鑄造廠。'),
    ('The furnaces never cooled after the Fracture. Mind the vents, and the barrels.', '大斷裂之後，那裡的熔爐從來沒冷卻過。小心噴火口，還有那些油桶。'),
    ('All three Anchors burn bright. The Time Core is open to you now.', '三座時間錨都亮起來了。時間核心已經為你開啟。'),
    ('Chronos was built to protect us. Somewhere along the way it decided that protection meant forever.', '克洛諾斯是為了保護我們而造的。不知從什麼時候開始，它認定保護就等於永遠。'),
    ('Mina, Dr. Voss, Dorran... everyone you saved is here. Their hope is part of your timeline now.', '米娜、沃斯博士、多倫……你救回來的人都在這裡。他們的希望，現在也是你時間線的一部分。'),
    ('Some of our people are still lost in the frozen hours. Find them, if you can, before the end.', '還有些人迷失在凍結的時刻裡。如果可以，在一切結束前找到他們。'),
    ("Hey, you're the one with the Echo Gauntlet! Name's Kai. I keep this place running.", '嘿，你就是戴著殘影手甲的那個人！我叫凱，這地方能運作都靠我。'),
    ('Quick lesson. Your Echo replays your last five seconds, attacks included.', '快速教學。你的殘影會重播你最近五秒的動作，攻擊也包含在內。'),
    ('Hit that training dummy, then summon your Echo and hit it again while your past self does the same.', '先打那個訓練假人，然後召喚殘影，趁過去的你出手時再打一次。'),
    ('When both timelines land within a heartbeat, you get a Resonance. Show me one!', '兩條時間線在一瞬間同時命中，就會產生「共鳴」。打一次給我看看！'),
    ('Oh, and if you find any Chrono Gears out there, bring me three. I can build you something special.', '對了，如果你在外面找到時之齒輪，帶三個給我。我可以幫你做個好東西。'),
    ('Ha! Did you see that? Two of you, one perfect hit!', '哈！看到了沒？兩個你，一記完美的攻擊！'),
    ('Take this Thorn Matrix. Dash straight through anything that gets in your way.', '這個荊棘矩陣給你。擋路的東西，直接衝過去就對了。'),
    ('Three Chrono Gears! Give me a second... there.', '三個時之齒輪！給我一秒鐘……好了。'),
    ('A Phase Engine. Your dash can fire twice before it needs to cool down.', '相位引擎。你的衝刺在冷卻前可以連續用兩次。'),
    ('Chrono Gears found: {}/{}. They tend to end up in old supply chests.', '已找到的時之齒輪：{}/{}。它們通常會出現在舊的補給箱裡。'),
    ("Tip: the Aeon Cleaver smashes straight through a Bulwark's shield. BOLT-7 sells one.", '提示：永劫巨刃可以直接砸碎壁壘守衛的護盾。BOLT-7 有在賣。'),
    ("The Sanctuary's generators have never sounded better. That's your doing, you know.", '庇護所的發電機從來沒有這麼順過。這可是你的功勞。'),
    ('Need a refresher? Perfect parry with right click just before a hit lands. It refills your Energy.', '需要複習嗎？在攻擊打中你之前按右鍵，就是完美格擋。它會補充你的能量。'),
    ('GREETINGS, CUSTOMER. BOLT-7 TRADING PROTOCOL: ONLINE.', '歡迎光臨，顧客。BOLT-7 交易協定：已上線。'),
    ('I ACCEPT CHRONO SHARDS. I DO NOT ACCEPT HAGGLING. HAVE A PRODUCTIVE APOCALYPSE.', '本機接受時之碎片。本機不接受殺價。祝您有個高效率的末日。'),
    ("Wh-who's there? Are you real, or another echo of this street?", '誰、誰在那裡？你是真的，還是這條街的另一個殘影？'),
    ("I'm real. Elder Iris sent me. Let's get you home.", '我是真的。艾莉絲長老派我來的。我們回家吧。'),
    ("Home... I've been delivering the same letter for what feels like a hundred years.", '回家……我感覺自己好像送同一封信送了一百年。'),
    ("Here, take these. I won't need them where it's safe. Thank you, Mender.", '這些給你。到了安全的地方我就用不到了。謝謝你，修復者。'),
    ('I can hear the clocks ticking again. I never knew such a small sound could feel so warm.', '我又聽得到時鐘的滴答聲了。我從來不知道，這麼小的聲音也能這麼溫暖。'),
    ('I still have that letter, you know. Maybe one day the city will be awake enough to read it.', '那封信我還留著喔。也許有一天，這座城市會清醒到能讀它。'),
    ('Stay back! The Eye can see two timelines at once. It sees you right now.', '別過來！那隻眼睛能同時看見兩條時間線。它現在就看著你。'),
    ("Then it'll see me get you out of here.", '那它就會看到我把你帶出去。'),
    ('I helped design Chronos. I wanted a guardian that would never let Aurelia fall.', '克洛諾斯是我參與設計的。我想要一個永遠不會讓奧瑞莉亞倒下的守護者。'),
    ('Take this crystal. It amplifies the overlap between you and your Echo. Use it well.', '這顆水晶給你。它能放大你和殘影之間的重疊。好好利用它。'),
    ("Chronos isn't evil. It's frightened. It learned fear from us.", '克洛諾斯不是邪惡的。它只是害怕。恐懼是它從我們身上學來的。'),
    ('If you face it, remember: it copies what it sees. Even your Echo.', '如果你要面對它，記住：它會模仿它看到的東西。連你的殘影也是。'),
    ("Took you long enough. I've been dodging the same fire vent for ten thousand loops.", '你也來得太慢了吧。同一個噴火口我已經躲了一萬輪了。'),
    ("These tonics kept me sane. Take them, and the shards. I'll find my own way to the Gate.", '這些藥劑讓我撐著沒發瘋。拿去吧，碎片也是。我自己會找路去時間之門。'),
    ('The Forge Warden used to be our foreman unit. Smash it into the walls. It never could turn well.', '熔爐典獄長以前是我們的工頭機。讓它撞牆，它從來就不太會轉彎。'),
    ("Kai's got me fixing the generators. Feels good to make something that isn't on fire.", '凱叫我來修發電機。能做點不會著火的東西，感覺真好。'),
    ('So you made it. I remember this moment. I remember it many, many times.', '你終於來了。我記得這一刻。我記得它很多很多次了。'),
    ('Who are you?', '你是誰？'),
    ('An Echo that was never called back. A Mender from a timeline that failed.', '一個從未被召回的殘影。一個來自失敗時間線的修復者。'),
    ('Chronos waits above. It will raise a shield no single soul can break. You know what to do.', '克洛諾斯在上面等著。它會展開任何單獨一人都打不破的護盾。你知道該怎麼做。'),
    ('Everyone came home this time. Maybe this time, you will too.', '這一次，大家都回家了。也許這一次，你也可以。'),
    ('In my timeline, we left people behind. Time remembers who was abandoned.', '在我的時間線裡，我們丟下了一些人。時間會記得誰被拋棄了。'),
    ('WHY... DO YOU PERSIST. I OFFERED YOU AN HOUR THAT WOULD NEVER END.', '為什麼……你還要堅持。我給了你一個永遠不會結束的時刻。'),
    ("An hour that never ends isn't a life. It's a memory with nobody left to remember it.", '永遠不會結束的時刻不是人生。那只是一段沒有人能記得的回憶。'),
    ('WITHOUT ME... THE CITY WILL GROW OLD. IT WILL BREAK. IT WILL DIE.', '沒有我……這座城市會老去。會崩壞。會死去。'),
    ("Maybe. But it'll get to live first.", '也許吧。但它至少能先活過。'),
    ('...THEN LET THE CLOCKS TURN AGAIN, MENDER. I WILL... WATCH.', '……那就讓時鐘再次轉動吧，修復者。我會……看著。'),
    # 前三隻 Boss 倒下後的對話（Dialogue.cpp 的 bossLastWords）
    ('THE GATE... STAYS... SHUT. THAT WAS... MY ONLY ORDER.', '大門……不准……打開。那是……我唯一的命令。'),
    ('Your order expired a long time ago. You can rest now.', '你的命令早就失效了。你可以休息了。'),
    ("The city's time anchor is turning again. Well done, Mender. Come home when you're ready.", '城市的時間錨又開始轉動了。做得好，修復者。準備好就回來吧。'),
    ('IN THE OTHER TIMELINE... YOU LOST. I SAW IT.', '在另一條時間線裡……你輸了。我看見了。'),
    ('Then that timeline needed a better Echo.', '那條時間線缺的是一個更好的殘影。'),
    ("The lab's anchor is stable. Two down. I can feel the Foundry waking up.", '實驗室的時間錨穩定了。已經兩個了。我感覺得到熔火鑄造廠正在甦醒。'),
    ('I WAS REBUILT... TO BURN FOREVER. WHY... IS IT GETTING COLD?', '我被重建……是為了永遠燃燒。為什麼……開始變冷了？'),
    ('Because the fire is finally allowed to go out.', '因為那把火終於可以熄滅了。'),
    ('Only the Core remains. Whatever waits there, we face it together.', '只剩下時間核心了。不管那裡有什麼在等著，我們一起面對。'),
]
# 打倒 Boss 的勝利畫面與獎勵清單（PlayScene::onBossDefeated）
for en, zh in [('VICTORY', '挑戰成功'), ('VICTORY REWARDS', '勝利獎勵'), ('+{} Chrono Shards', '時之碎片 +{}'),
               ('+{} EXP', '經驗值 +{}'), ('Level Up! Lv {}', '升級！等級 {}'),
               ('HP and Energy fully restored', '生命與能量已補滿')]:
    add(en, zh)
for en, zh in D:
    add(en, zh)
add('{} Chrono Shards', '{} 時之碎片')
add('{} Chrono Shards + Repair Kit x{}', '{} 時之碎片 + 修復包 x{}')
add('{} Chrono Shards + Chrono Tonic x{}', '{} 時之碎片 + 時之藥劑 x{}')
add('{} Chrono Shards (relic already owned)', '{} 時之碎片（已擁有這個遺物）')
add('Chrono Gear ({}/{})', '時之齒輪（{}/{}）')

# ---------------- 劇情 ----------------
STORY = [
    ('Aurelia was a city that ran on time itself.', '奧瑞莉亞，是一座以「時間」本身為動力的城市。'),
    ('At its heart turned the Chrono Core, guarded by an intelligence called Chronos.', '城市的中心轉動著時之核心，由名為克洛諾斯的智慧守護。'),
    ('Then came the Fracture. The Core shattered, and the city broke into a thousand frozen hours.', '然後，大斷裂發生了。核心碎裂，整座城市碎成了上千段凍結的時刻。'),
    ('Chronos made a choice: if the city could not be saved, it would be preserved. Forever.', '克洛諾斯做出了選擇：如果城市救不了，那就把它保存下來。永遠。'),
    ('Streets froze mid-step. Machines turned on their makers. Time stopped asking permission.', '街道凍結在半步之間。機器反過來攻擊它們的創造者。時間不再徵求任何人的同意。'),
    ('But one device survived the Fracture: an Echo Gauntlet, able to remember five seconds of a life.', '但有一件裝置在大斷裂中倖存：殘影手甲，能記住一個人五秒鐘的人生。'),
    ('And one Mender, waking up in the last place where time still moves.', '還有一位修復者，在最後一個時間仍在流動的地方醒來。'),
    ("The Core's final gear slid into place, and the frozen hour shattered like glass.", '核心的最後一個齒輪歸位，凍結的時刻像玻璃一樣碎裂。'),
    ('Across Aurelia, a thousand stopped clocks drew breath at once.', '奧瑞莉亞各處，上千座停擺的時鐘同時吸了一口氣。'),
    ('Mina finally delivered her letter. Dr. Voss began to rebuild, carefully this time. Dorran lit the furnaces, the safe way.', '米娜終於送出了她的信。沃斯博士開始重建，這次格外小心。多倫用安全的方式點燃了熔爐。'),
    ('Because no one was left behind, the timeline held, and the Mender did not have to stay inside it.', '因為沒有任何人被拋下，時間線穩住了，修復者也不必留在裡面。'),
    ('Some nights, when the city is quiet, people swear they see a faint teal shimmer walking beside them.', '有些夜晚，當城市安靜下來，人們發誓看見一道淡淡的青色微光走在身旁。'),
    ('Just an Echo. Coming home.', '只是一個殘影。正在回家。'),
    ('ENDING: ECHOES HOME', '結局：殘影歸鄉'),
    ('Time returned to Aurelia, but the seam where it broke would not close on its own.', '時間回到了奧瑞莉亞，但斷裂的縫隙不會自己癒合。'),
    ('Someone had to hold it. The Mender stepped into the seam and became an Echo, five seconds wide.', '總得有人撐住它。修復者走進縫隙，成為一道只有五秒寬的殘影。'),
    ("The people who were found woke to a city reborn. The ones who weren't still drift between the hours.", '被找到的人在重生的城市中醒來。沒被找到的人，仍在時刻之間漂流。'),
    ('And at the edge of time, a lone ember keeps the clocks turning.', '而在時間的盡頭，一點孤獨的餘燼讓時鐘繼續轉動。'),
    ('ENDING: LONE EMBER', '結局：孤燼'),
    ('(Rescue every survivor to change this fate.)', '（救出所有倖存者，就能改變這個命運。）'),
    ('Chapter 0 - The Last Sanctuary', '序章 - 最後的庇護所'),
    ('Chapter 1 - The Silent City', '第一章 - 寂靜之城'),
    ('Chapter 2 - The Forbidden Lab', '第二章 - 禁忌實驗室'),
    ('Chapter 3 - The Molten Foundry', '第三章 - 熔火鑄造廠'),
    ('Final Chapter - The Time Core', '終章 - 時間核心'),
]
for en, zh in STORY:
    add(en, zh)

# ---------------- 地圖、告示牌 ----------------
MAPS = {'The Last Sanctuary': '最後的庇護所', 'The Silent City': '寂靜之城', "Warden's Yard": '典獄長的庭院',
        'The Forbidden Lab': '禁忌實驗室', 'Observation Deck': '觀測甲板', 'The Molten Foundry': '熔火鑄造廠',
        'The Crucible': '熔爐坩堝', 'The Time Core': '時間核心', 'The Shattered Hour': '破碎的時刻'}
for k, v in MAPS.items():
    add(k, v)
SIGNS = [
    ('CITY NOTICE: Patrol units guard the avenue. Dash (Space) through attacks and parry (Right Click) just before a hit.', '城市公告：大道由巡邏機看守。用衝刺（Space）穿過攻擊，在被打中前一刻格擋（右鍵）。'),
    ('PRESSURE LOCK: Both plates must be held at once. Stand on one, walk to the other within 5 seconds, then summon your Echo (E).', '壓力鎖：兩塊踏板必須同時被踩住。先站上一塊，5 秒內走到另一塊，再召喚殘影（E）。'),
    ('A cracked wall... Old maintenance notes say a Shockwave (Q) can break through.', '一面有裂痕的牆……舊的維修紀錄寫著，時空震盪（Q）可以把它打穿。'),
    ('LAB MEMO: Laser grids cycle on and off. Watch the emitters, then move between pulses.', '實驗室備忘：雷射網會週期性開關。看準發射器，在兩次脈衝之間通過。'),
    ('DUAL LOCK: Two plates, one moment. Your Echo can hold the far plate for you.', '雙重鎖：兩塊踏板，同一個瞬間。你的殘影可以幫你踩住遠處那塊。'),
    ('WARNING: Containment door B requires two operators.', '警告：B 號隔離門需要兩名操作員。'),
    ('FOUNDRY SAFETY: Vents flare orange before they erupt. Barrels explode. Explosions hurt everyone.', '鑄造廠安全守則：噴火口噴發前會先亮橘光。油桶會爆炸。爆炸誰都會受傷。'),
    ('LINE CONTROL: Hold both plates at once to release the freight door.', '產線控制：同時踩住兩塊踏板，貨運門才會打開。'),
    ('Heat has cracked the east wall. Something glints behind it.', '高溫讓東邊的牆裂開了。牆後面有東西在閃光。'),
    ('THE LAST LOCK: Two hearts, one heartbeat. Hold both seals at once.', '最後的鎖：兩顆心，同一次心跳。同時守住兩道封印。'),
    ('SANCTUARY LOG: The Time Gate leads to every district you have unlocked. Save terminals fully restore you.', '庇護所紀錄：時間之門可以通往你解鎖過的每個區域。存檔點會讓你完全恢復。'),
    ('TRAINING YARD: Hit a dummy, summon your Echo (E), then hit it again as your past self does. Two hits within 0.4s = Resonance.', '訓練場：先打假人，召喚殘影（E），趁過去的你出手時再打一次。0.4 秒內命中兩次 = 共鳴。'),
]
for en, zh in SIGNS:
    add(en, zh)

# ---------------- 互動提示、橫幅 ----------------
for k, v in NAMES.items():
    add('[F] Talk to ' + k, '[F] 和' + v + '說話')
for k, v in [('Mina', '米娜'), ('Dr. Voss', '沃斯博士'), ('Dorran', '多倫')]:
    add(k + ' was sent back to the Sanctuary.', v + '已經被送回庇護所。')
for en, zh in [('[F] Open', '[F] 打開'), ('[F] Save & Restore', '[F] 存檔並恢復'), ('[F] Open the Time Gate', '[F] 開啟時間之門'),
               ('[F] Read', '[F] 閱讀'), ('[F] Talk', '[F] 說話'), ('A sealed gate grinds open.', '封鎖的大門轟隆隆地打開了。'),
               ('A hidden passage!', '發現隱藏通道！'), ('TERMINAL LOG', '終端紀錄'), ('Rest & Save', '休息並存檔'),
               ('Return to the Sanctuary', '返回庇護所'), ('Leave', '離開'), ('SAVE TERMINAL', '存檔點'),
               ('Progress saved. HP and Energy restored.', '進度已儲存。生命和能量已恢復。'), ('ACQUIRED', '獲得'),
               ('TIME ANCHOR RESTORED', '時間錨已修復'), ('ANCHOR REWARD', '時間錨獎勵'), ('REWARD', '獎勵'),
               ('The Forbidden Lab is now open at the Time Gate.', '時間之門現在可以前往禁忌實驗室了。'),
               ('The Molten Foundry is now open at the Time Gate.', '時間之門現在可以前往熔火鑄造廠了。'),
               ('The path to the Time Core is open.', '通往時間核心的道路開啟了。'), ('THE HOUR IS BROKEN', '時刻已被打破'),
               ('A portal home has opened.', '回家的傳送門開啟了。'), ('Quest log updated  [L]', '任務日誌已更新  [L]'),
               ('BOSS {} / {} DOWN', 'Boss {} / {} 擊破'), ('Upgrade: ', '強化：'), ('Relic: ', '遺物：')]:
    add(en, zh)

ACH = [('Untouched', '毫髮無傷', 'Defeat any boss without taking damage.', '在不受傷的情況下打倒任一 Boss。'),
       ('Relic Keeper', '遺物收藏家', 'Own 6 relics at once.', '同時擁有 6 個遺物。'),
       ('No One Left Behind', '一個都不放棄', 'Complete every side quest.', '完成所有支線任務。'),
       ('Echo Hunter', '殘影獵人', 'Defeat 20 enemies with your Echo.', '用殘影打倒 20 個敵人。'),
       ('Perfect Timing', '完美時機', 'Land 10 perfect parries.', '完成 10 次完美格擋。'),
       ('Embers Return', '餘燼歸來', 'Finish the game.', '破關。'),
       ('Against the Clock', '與時間賽跑', 'Complete the Boss Rush challenge.', '完成 Boss 連戰挑戰。'),
       ('Buried Past', '埋藏的過去', 'Discover a hidden area.', '發現隱藏區域。'),
       ('Echoes Home', '殘影歸鄉', 'Reach the true ending.', '達成真結局。')]
for en, zh, den, dzh in ACH:
    add(en, zh)
    add(den, dzh)
    add('Achievement: ' + en, '成就：' + zh)

QUESTS = [('Awakening', '甦醒', 'Speak with Elder Iris in the Sanctuary.', '在庇護所和艾莉絲長老說話。'),
          ('The Silent City', '寂靜之城', 'Cross the Silent City, defeat The Warden and restore the first Time Core.', '穿越寂靜之城，打倒典獄長，修復第一座時間錨。'),
          ('The Forbidden Lab', '禁忌實驗室', 'Descend into the Forbidden Lab and defeat The Paradox.', '深入禁忌實驗室，打倒悖論之眼。'),
          ('The Molten Foundry', '熔火鑄造廠', 'Brave the Molten Foundry and defeat The Forge Warden.', '闖過熔火鑄造廠，打倒熔爐典獄長。'),
          ('The Time Core', '時間核心', 'Ascend to the Time Core and face Chronos.', '登上時間核心，面對克洛諾斯。'),
          ('Lost in the Ruins', '迷失廢墟', 'Find Mina, a survivor missing in the Silent City.', '找到在寂靜之城失蹤的倖存者米娜。'),
          ('The Last Researcher', '最後的研究員', 'Rescue the researcher trapped in the Forbidden Lab.', '救出被困在禁忌實驗室的研究員。'),
          ('The Last Shift', '最後一班', 'Rescue the worker trapped in the Molten Foundry.', '救出被困在熔火鑄造廠的工人。'),
          ('Spare Parts', '備用零件', 'Recover 3 Chrono Gears for Kai. They are hidden in chests across the chapters.', '幫凱找回 3 個時之齒輪。它們藏在各章節的寶箱裡。'),
          ('Two Timelines', '兩條時間線', 'At the training yard, hit a dummy with you and your Echo at the same time.', '在訓練場，讓你和殘影同時打中假人。')]
for en, zh, den, dzh in QUESTS:
    add(en, zh)
    add(den, dzh)

# ---------------- HUD ----------------
add('LV {}', '等級 {}')
add('TIMELINE {}s', '時間線 {} 秒')
add('{} FPS', '{} FPS')
add(K('WASD Move / Face'), 'WASD 移動 / 轉向   左鍵 攻擊   右鍵 格擋   Space 衝刺')
add(K('Q Shockwave   E Summon'), 'Q 時空震盪   E 召喚殘影   R 時間裂解   F 互動   I 背包   L 任務')
add('Talk to Elder Iris to begin.', '先去和艾莉絲長老說話吧。')
add('Step into the Time Gate when you are ready.', '準備好了就走進時間之門。')
for en, zh in [('LMB', '左鍵'), ('SPACE', '空白'), ('RMB', '右鍵'), ('Dash', '衝刺'), ('Parry', '格擋'),
               ('Shockwave', '時空震盪'), ('Echo', '殘影'), ('Time Rift', '時間裂解'), ('Repair', '修復')]:
    add(en, zh)
add('SHIELDED - strike two nodes at the same time', '護盾中 - 同時攻擊兩個節點')
add('VULNERABLE!', '破綻！')
add('STAGGERED!', '失衡！')
add('BOSS RUSH  {} / {}   {}:{}', 'Boss 連戰  {} / {}   {}:{}')

# ---------------- 主選單 ----------------
for en, zh in [('New Game', '新遊戲'), ('Continue', '繼續遊戲'), ('Boss Rush', 'Boss 連戰'), ('Settings', '設定'),
               ('About', '關於'), ('Exit', '離開遊戲'), ('Language: 繁體中文', '語言：繁體中文'),
               ('Echoes of a Shattered Hour', '破碎時刻的殘響'), ('SETTINGS', '設定'),
               ('[W/S] Select   [A/D] Adjust   [Esc] Back', '[W/S] 選擇   [A/D] 調整   [Esc] 返回'),
               ('ABOUT  -  HOW TO PLAY', '關於  -  遊戲玩法'), ('ABOUT  -  CREDITS', '關於  -  製作名單'),
               ('You are the last Mender of Aurelia, a city frozen by its own guardian.', '你是奧瑞莉亞最後的修復者，這座城市被它自己的守護者凍結了。'),
               ('Your Echo Gauntlet records the last 5 seconds of your actions.', '你的殘影手甲會記錄你最近 5 秒的行動。'),
               ('Summon your Echo to replay them: two of you, fighting in one moment.', '召喚殘影把它們重播出來：兩個你，在同一個瞬間戰鬥。'),
               ('CHRONO ECHO  -  an original game written in C++ with Allegro 5.', 'CHRONO ECHO  -  以 C++ 與 Allegro 5 製作的原創遊戲。'),
               ('Course: Introduction to Programming II (I2P2), Final Project 2026.', '課程：程式設計二（I2P2），2026 期末專題。'),
               ('Environment, enemy and item sprites: Thetra00 SciFi Dungeon Tileset (CC0)', '場景、敵人與道具圖：Thetra00 SciFi Dungeon Tileset（CC0）'),
               ('Characters, bosses, relics, portraits and story art: AI-generated (ChatGPT)', '角色、Boss、遺物、立繪與劇情插圖：AI 生成（ChatGPT）'),
               ('Particles and sound effects: Kenney.nl (CC0)', '粒子特效與音效：Kenney.nl（CC0）'),
               ('Music: yd and SRG774 via OpenGameArt (CC0)', '音樂：yd 與 SRG774，來自 OpenGameArt（CC0）'),
               ('Fonts: Cubic 11 and Oxanium (SIL Open Font License)', '字型：俐方體 11 號與 Oxanium（SIL Open Font License）'),
               ('Full asset list with sources: ASSET_CREDITS.md', '完整素材來源：ASSET_CREDITS.md'),
               ('[A/D] Page {}/{}   [Esc] Back', '[A/D] 第 {}/{} 頁   [Esc] 返回'),
               ('[W/S] Select   [Enter] Confirm', '[W/S] 選擇   [Enter] 確認'),
               ('Start over? Your save will be lost.', '要重新開始嗎？目前的存檔會被覆蓋。'),
               ('Yes, start over', '是，重新開始'), ('No', '否')]:
    add(en, zh)
add(K('WASD  Move'), 'WASD  移動 / 轉向（A D 轉身）')
add(K('Left Click / J'), '左鍵 / J  攻擊             右鍵 / K  完美格擋')
add(K('Space  Dash'), 'Space  衝刺                Q  時空震盪（可以打破有裂痕的牆）')
add(K('E  Summon Echo'), 'E  召喚殘影                R  時間裂解（讓敵人變慢）')
add(K('1 2 3 / Tab'), '1 2 3 / Tab  切換武器      H  使用修復包')
add(K('F  Interact'), 'F  互動    I  背包    L  任務日誌    M  小地圖    Esc  暫停')

# ---------------- 各種介面 ----------------
for en, zh in [('[F] Continue', '[F] 繼續'), ('PURCHASE COMPLETE. PLEASURE DOING BUSINESS.', '交易完成。合作愉快。'),
               ('TRANSACTION DENIED.', '交易拒絕。'), ('BOLT-7 TRADING POST', 'BOLT-7 交易站'), ('{} shards', '{} 碎片'),
               ('OWNED', '已擁有'), ('Carrying: {} / {}', '持有：{} / {}'),
               ('Damage {} per hit   |   {} hits/s', '每擊傷害 {}   |   每秒 {} 次'),
               ('Core Reinforcement', '核心強化'),
               ('BOLT-7 bolts extra plating onto your suit. Permanently raises Max HP by 20.', 'BOLT-7 幫你的戰鬥服加裝額外裝甲。永久提升 20 點最大生命。'),
               ('Purchased {} / {}', '已購買 {} / {}'), ('[W/S] Browse   [F] Buy   [Esc] Leave', '[W/S] 瀏覽   [F] 購買   [Esc] 離開'),
               ('WEAPONS', '武器'), ('RELICS', '遺物'), ('ITEMS', '道具'), ('??? (not found)', '???（尚未取得）'),
               ('Sold by BOLT-7 in the Sanctuary.', '庇護所的 BOLT-7 有在賣。'),
               ('DPS {}  (+{} vs equipped)', '每秒傷害 {}  （比目前裝備 +{}）'),
               ('DPS {}  (-{} vs equipped)', '每秒傷害 {}  （比目前裝備 -{}）'),
               ('Unknown Relic', '未知的遺物'), ('Sold by BOLT-7.', 'BOLT-7 有在賣。'),
               ('Found in chests, rewards or bosses.', '可以從寶箱、獎勵或 Boss 取得。'), ('Relics owned: {} / {}', '擁有的遺物：{} / {}'),
               ('[F] Use', '[F] 使用'), ('LEVEL {}', '等級 {}'),
               ('[A/D] Tabs   [W/S] Select   [F] Equip / Use   [Esc] Close', '[A/D] 分頁   [W/S] 選擇   [F] 裝備 / 使用   [Esc] 關閉'),
               ('LEVEL UP', '升級'), ('Level {}  -  Choose one upgrade', '等級 {}  -  選擇一項強化'),
               ('VITALITY', '生命'), ('CAPACITY', '能量'), ('POWER', '力量'), ('ARMOR', '護甲'), ('SWIFTNESS', '迅捷'),
               ('PRECISION', '精準'), ('Max HP +{}', '最大生命 +{}'), ('Max Energy +{}', '最大能量 +{}'),
               ('Attack +{}', '攻擊力 +{}'), ('Defense +{}', '防禦力 +{}'), ('Move Speed +{}', '移動速度 +{}'),
               ('Echo Damage +{}%', '殘影傷害 +{}%'), ('Crit Chance +{}%', '暴擊率 +{}%'),
               ('[A/D] Choose   [F] Confirm', '[A/D] 選擇   [F] 確認'), ('PAUSED', '暫停'), ('Resume', '繼續'),
               ('Inventory', '背包'), ('Quest Log', '任務日誌'), ('Codex & Achievements', '圖鑑與成就'),
               ('Save & Quit to Title', '存檔並回到標題畫面'), ('   |   Play time {} min', '   |   遊戲時間 {} 分鐘'),
               ('QUEST LOG', '任務日誌'), ('MAIN STORY', '主線'), ('SIDE QUESTS', '支線任務'), ('[Esc] Close', '[Esc] 關閉'),
               ('ENEMIES', '敵人'), ('BOSSES', 'Boss'), ('ACHIEVEMENTS', '成就'), ('STATS', '統計'),
               ('HP {}   Damage {}   Defeated {}', '生命 {}   傷害 {}   打倒 {}'), ('Not yet encountered', '尚未遭遇'),
               ("Aurelia's prison guardian. Its charge is unstoppable, but it never learned to turn. Make it hit the wall.", '奧瑞莉亞的監獄守衛。它的衝鋒勢不可擋，卻從來沒學會轉彎。讓它去撞牆。'),
               ('An observation engine that sees two timelines. Its twin shield nodes must be struck at the same moment.', '能同時看見兩條時間線的觀測引擎。它的兩個護盾節點必須在同一瞬間被擊中。'),
               ("The Foundry's foreman unit, rebuilt in fire. Leaves molten pools wherever it slams.", '鑄造廠的工頭機，在烈火中重生。重擊過的地方都會留下熔岩池。'),
               ('The guardian intelligence of the Chrono Core. It froze a city to save it, and calls that mercy.', '時之核心的守護智慧。它為了拯救一座城市而把它凍結，還稱之為慈悲。'),
               ('Defeated x{}', '打倒 x{}'),
               ('[A/D] Tabs   [W/S] Browse   [Esc] Close', '[A/D] 分頁   [W/S] 瀏覽   [Esc] 關閉'), ('TIME GATE', '時間之門'),
               ('LOCKED', '未解鎖'),
               ('Return to the Sanctuary. Rest, trade with BOLT-7 and talk to the survivors.', '回到庇護所。休息、和 BOLT-7 交易、和倖存者聊天。'),
               ('Overgrown streets frozen mid-step. Patrol units still walk their routes. Guarded by The Warden.', '長滿植物、凍結在半步之間的街道。巡邏機仍在走著它們的路線。由典獄長看守。'),
               ('Where the Core was born. Laser grids, double switches, and an Eye that sees two timelines.', '核心誕生的地方。雷射網、雙重開關，還有一隻看得見兩條時間線的眼睛。'),
               ('Furnaces that never cooled. Conveyor belts, fire vents and volatile barrels. Guarded by The Forge Warden.', '從未冷卻的熔爐。輸送帶、噴火口和易爆桶。由熔爐典獄長看守。'),
               ('Floating ruins around the shattered heart of time. Chronos waits at the summit.', '環繞著破碎時間之心的浮空廢墟。克洛諾斯在頂端等待。'),
               ('Restore the previous Time Anchor to unlock this chapter.', '修復前一座時間錨才能解鎖這一章。'),
               ('[A/D] Select   [F] Travel   [Esc] Close', '[A/D] 選擇   [F] 出發   [Esc] 關閉'),
               ('Music Volume', '音樂音量'), ('Sound Effects', '音效音量'), ('Screen Shake', '畫面震動'), ('Fullscreen', '全螢幕'),
               ('Back', '返回'), ('ON', '開'), ('OFF', '關'), ('TIMELINE COLLAPSED', '時間線崩潰'),
               ('Your echo fades... but the Gauntlet remembers.', '你的殘響漸漸消散……但手甲還記得。'),
               ('Retry Boss Rush', '重新挑戰 Boss 連戰'), ('Rewind to Last Checkpoint', '倒轉回上一個存檔點'),
               ('Return to Title', '回到標題畫面'),
               ('[F] Next   [Esc] Skip', '[F] 下一頁   [Esc] 跳過'), ('{} / {}    [F] Next   [Esc] Skip', '{} / {}    [F] 下一頁   [Esc] 跳過'),
               ('BOSS RUSH COMPLETE', 'Boss 連戰完成'), ('ECHOES HOME', '殘影歸鄉'), ('LONE EMBER', '孤燼'),
               ('Clear time', '通關時間'), ('Bosses defeated', '打倒的 Boss'), ('Perfect parries', '完美格擋'),
               ('Damage taken', '受到傷害'), ('Play time', '遊戲時間'), ('Enemies defeated', '打倒的敵人'),
               ('{}  (Echo: {})', '{}  （殘影：{}）'), ('Damage dealt', '造成傷害'), ('Deaths', '死亡次數'),
               ('Survivors rescued', '救出的倖存者'), ('Collection', '收集率'), ('Achievements', '成就'), ('RANK', '評價'),
               ('Retry', '再試一次'), ('{}h {}m {}s', '{} 時 {} 分 {} 秒'), ('Restart (New Game)', '重新開始（新遊戲）')]:
    add(en, zh)

# 統計頁：原文用空白對齊，中文版也用空白對齊（中文字算 2 格）
STATS = [('Play time', '遊戲時間', '{}m {}s', '{} 分 {} 秒'), ('Enemies defeated', '打倒的敵人', '{}', '{}'),
         ('  ...by your Echo', '  ……其中殘影', '{}', '{}'), ('Perfect parries', '完美格擋', '{}', '{}'),
         ('Damage dealt', '造成傷害', '{}', '{}'), ('Damage taken', '受到傷害', '{}', '{}'), ('Deaths', '死亡次數', '{}', '{}'),
         ('Shards collected', '收集的碎片', '{}', '{}'), ('Chests opened', '打開的寶箱', '{}', '{}'),
         ('Survivors rescued', '救出的倖存者', '{} / {}', '{} / {}')]
for en, zh, ven, vzh in STATS:
    lit = [s for s in SRC if s.startswith(en + '  ') or (s.startswith(en) and s.endswith(' ') and len(s) > 15)]
    lit = sorted(set(lit))
    assert len(lit) == 1, (en, lit)
    add(lit[0] + ven, pad(zh, len(lit[0])) + vzh)
# 背包能力值：同樣用空白對齊
for en, zh, unit in [('Max HP', '最大生命', '{}'), ('Max Energy', '最大能量', '{}'), ('Attack', '攻擊力', '{}'),
                     ('Defense', '防禦力', '{}'), ('Speed', '移動速度', '{}'), ('Crit Chance', '暴擊率', '{}%'),
                     ('Echo Damage', '殘影傷害', '{}%')]:
    lit = sorted({s for s in SRC if s.startswith(en + ' ') and s.endswith('  ') and len(s) == 14})
    assert len(lit) == 1, (en, lit)
    add(lit[0] + unit, pad(zh, 14) + unit)

out = os.path.join('assets', 'lang', 'zh_TW.txt')
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'w', encoding='utf-8', newline='\n') as f:
    f.write('# CHRONO ECHO 繁體中文翻譯表\n')
    f.write('# 格式：英文<Tab>中文（英文必須和程式裡的字串完全一樣）。{} 代表數字，會照順序填回去。\n')
    f.write('# 找不到的句子會直接顯示英文，所以漏翻不會讓遊戲壞掉。\n')
    for k, v in T.items():
        assert '\t' not in k and '\t' not in v
        assert k.count('{}') == v.count('{}'), (k, v)
        f.write(k.replace('\n', '\\n') + '\t' + v.replace('\n', '\\n') + '\n')
print('entries', len(T))
