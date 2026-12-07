#include "Dialogue.h"

// 小工具：讓台詞表寫起來短一點
static DialogLine L(const char* who, const char* portrait, const std::string& text) { return {who, portrait, text}; }
static const char* IRIS = "Elder Iris";
static const char* KAI = "Kai";
static const char* BOLT = "BOLT-7";
static const char* YOU = "Mender";

static int gearCount(const Progress& p) {
    int n = 0;
    for (int i = 1; i <= 3; i++) n += p.has("gear_" + std::to_string(i)) ? 1 : 0;
    return n;
}

// 給予遺物；已經擁有就換成碎片
static std::string giveRelic(Progress& p, int relic) {
    if (p.player.relics[relic]) {
        p.player.shards += 100;
        return "100 Chrono Shards";
    }
    p.player.relics[relic] = true;
    return std::string("Relic: ") + relicInfo(relic).name;
}

Conversation talkTo(const std::string& id, Progress& p) {
    Conversation c;

    // ---------------- 艾瑞絲長老 ----------------
    if (id == "iris") {
        if (p.quest[Q_MAIN_TALK] == QUEST_ACTIVE) {
            c.lines = {
                L(IRIS, "iris", "You're awake. Good. For a moment I feared the Fracture had taken you too."),
                L(YOU, "hero", "Where... is this?"),
                L(IRIS, "iris", "The Sanctuary. The last place in Aurelia where time still moves forward."),
                L(IRIS, "iris", "When the Chrono Core shattered, the city broke into frozen hours. Our people are trapped inside them."),
                L(IRIS, "iris", "That gauntlet on your arm is an Echo Gauntlet. It remembers the last five seconds of your life."),
                L(IRIS, "iris", "Press E and your past self will step out of time and repeat everything you just did."),
                L(IRIS, "iris", "Two of you, one moment. That is how we break what Chronos has sealed."),
                L(IRIS, "iris", "Three Time Anchors hold the frozen hours in place. Restore them, and the way to the Core opens."),
                L(IRIS, "iris", "Start with the Silent City. The Time Gate behind me will take you there."),
                L(IRIS, "iris", "And Mender... a courier named Mina went into the city before it froze. If she still lives, bring her home."),
                L(IRIS, "iris", "Speak with Kai before you go. He'll teach you how to fight beside your own Echo."),
            };
            p.quest[Q_MAIN_TALK] = QUEST_DONE;
            p.quest[Q_MAIN_CITY] = QUEST_ACTIVE;
            p.quest[Q_SIDE_MINA] = QUEST_ACTIVE;
            c.after = "quest";
        } else if (!p.has("boss_warden")) {
            c.lines = {L(IRIS, "iris", "The Silent City waits beyond the Time Gate. The Warden guards its Anchor."),
                       L(IRIS, "iris", "If two switches are too far apart for one person, remember: you are never truly alone.")};
        } else if (!p.has("boss_paradox")) {
            c.lines = {L(IRIS, "iris", "The first Anchor hums again. I can feel the seconds returning."),
                       L(IRIS, "iris", "The Forbidden Lab is next. They built the Core there... and something still watches from inside."),
                       L(IRIS, "iris", "They say its Eye guards itself with two shields. Strike both at the same time.")};
        } else if (!p.has("boss_forge")) {
            c.lines = {L(IRIS, "iris", "Two Anchors restored. The Molten Foundry is all that remains."),
                       L(IRIS, "iris", "The furnaces never cooled after the Fracture. Mind the vents, and the barrels.")};
        } else {
            int s = p.survivorsRescued();
            c.lines = {L(IRIS, "iris", "All three Anchors burn bright. The Time Core is open to you now."),
                       L(IRIS, "iris", "Chronos was built to protect us. Somewhere along the way it decided that protection meant forever."),
                       s == 3 ? L(IRIS, "iris", "Mina, Dr. Voss, Dorran... everyone you saved is here. Their hope is part of your timeline now.")
                              : L(IRIS, "iris", "Some of our people are still lost in the frozen hours. Find them, if you can, before the end.")};
        }
        return c;
    }

    // ---------------- 工程師凱 ----------------
    if (id == "kai") {
        if (p.quest[Q_SIDE_TRAINING] == QUEST_LOCKED) {
            c.lines = {
                L(KAI, "kai", "Hey, you're the one with the Echo Gauntlet! Name's Kai. I keep this place running."),
                L(KAI, "kai", "Quick lesson. Your Echo replays your last five seconds, attacks included."),
                L(KAI, "kai", "Hit that training dummy, then summon your Echo and hit it again while your past self does the same."),
                L(KAI, "kai", "When both timelines land within a heartbeat, you get a Resonance. Show me one!"),
                L(KAI, "kai", "Oh, and if you find any Chrono Gears out there, bring me three. I can build you something special."),
            };
            p.quest[Q_SIDE_TRAINING] = QUEST_ACTIVE;
            p.quest[Q_SIDE_PARTS] = QUEST_ACTIVE;
            c.after = "quest";
        } else if (p.quest[Q_SIDE_TRAINING] == QUEST_ACTIVE && p.has("training_done")) {
            c.lines = {L(KAI, "kai", "Ha! Did you see that? Two of you, one perfect hit!"),
                       L(KAI, "kai", "Take this Thorn Matrix. Dash straight through anything that gets in your way.")};
            p.quest[Q_SIDE_TRAINING] = QUEST_DONE;
            c.reward = giveRelic(p, RELIC_THORN_MATRIX);
        } else if (p.quest[Q_SIDE_PARTS] == QUEST_ACTIVE && gearCount(p) >= 3) {
            c.lines = {L(KAI, "kai", "Three Chrono Gears! Give me a second... there."),
                       L(KAI, "kai", "A Phase Engine. Your dash can fire twice before it needs to cool down.")};
            p.quest[Q_SIDE_PARTS] = QUEST_DONE;
            c.reward = giveRelic(p, RELIC_PHASE_ENGINE);
        } else if (p.quest[Q_SIDE_PARTS] == QUEST_ACTIVE) {
            c.lines = {L(KAI, "kai", "Chrono Gears found: " + std::to_string(gearCount(p)) + "/3. They tend to end up in old supply chests."),
                       L(KAI, "kai", "Tip: the Aeon Cleaver smashes straight through a Bulwark's shield. BOLT-7 sells one.")};
        } else {
            c.lines = {L(KAI, "kai", "The Sanctuary's generators have never sounded better. That's your doing, you know."),
                       L(KAI, "kai", "Need a refresher? Perfect parry with right click just before a hit lands. It refills your Energy.")};
        }
        return c;
    }

    // ---------------- 商人 BOLT-7 ----------------
    if (id == "bolt") {
        c.lines = {L(BOLT, "bolt", "GREETINGS, CUSTOMER. BOLT-7 TRADING PROTOCOL: ONLINE."),
                   L(BOLT, "bolt", "I ACCEPT CHRONO SHARDS. I DO NOT ACCEPT HAGGLING. HAVE A PRODUCTIVE APOCALYPSE.")};
        c.after = "shop";
        return c;
    }

    // ---------------- 倖存者（章節中救援 / 庇護所閒聊） ----------------
    if (id == "mina") {
        if (!p.has("rescued_mina")) {
            c.lines = {L("Mina", "mina", "Wh-who's there? Are you real, or another echo of this street?"),
                       L(YOU, "hero", "I'm real. Elder Iris sent me. Let's get you home."),
                       L("Mina", "mina", "Home... I've been delivering the same letter for what feels like a hundred years."),
                       L("Mina", "mina", "Here, take these. I won't need them where it's safe. Thank you, Mender.")};
            p.set("rescued_mina");
            p.quest[Q_SIDE_MINA] = QUEST_DONE;
            p.player.shards += 80;
            p.player.items[ITEM_REPAIR_KIT] += 2;
            c.reward = "80 Chrono Shards + Repair Kit x2";
            c.after = "rescue";
        } else {
            c.lines = {L("Mina", "mina", "I can hear the clocks ticking again. I never knew such a small sound could feel so warm."),
                       L("Mina", "mina", "I still have that letter, you know. Maybe one day the city will be awake enough to read it.")};
        }
        return c;
    }
    if (id == "researcher") {
        if (!p.has("rescued_researcher")) {
            c.lines = {L("Dr. Voss", "researcher", "Stay back! The Eye can see two timelines at once. It sees you right now."),
                       L(YOU, "hero", "Then it'll see me get you out of here."),
                       L("Dr. Voss", "researcher", "I helped design Chronos. I wanted a guardian that would never let Aurelia fall."),
                       L("Dr. Voss", "researcher", "Take this crystal. It amplifies the overlap between you and your Echo. Use it well.")};
            p.set("rescued_researcher");
            p.quest[Q_SIDE_RESEARCHER] = QUEST_DONE;
            c.reward = giveRelic(p, RELIC_RESONANCE_CRYSTAL);
            c.after = "rescue";
        } else {
            c.lines = {L("Dr. Voss", "researcher", "Chronos isn't evil. It's frightened. It learned fear from us."),
                       L("Dr. Voss", "researcher", "If you face it, remember: it copies what it sees. Even your Echo.")};
        }
        return c;
    }
    if (id == "worker") {
        if (!p.has("rescued_worker")) {
            c.lines = {L("Dorran", "worker", "Took you long enough. I've been dodging the same fire vent for ten thousand loops."),
                       L("Dorran", "worker", "These tonics kept me sane. Take them, and the shards. I'll find my own way to the Gate."),
                       L("Dorran", "worker", "The Forge Warden used to be our foreman unit. Smash it into the walls. It never could turn well.")};
            p.set("rescued_worker");
            p.quest[Q_SIDE_WORKER] = QUEST_DONE;
            p.player.shards += 120;
            p.player.items[ITEM_CHRONO_TONIC] += 2;
            c.reward = "120 Chrono Shards + Chrono Tonic x2";
            c.after = "rescue";
        } else {
            c.lines = {L("Dorran", "worker", "Kai's got me fixing the generators. Feels good to make something that isn't on fire.")};
        }
        return c;
    }
    if (id == "watcher") {
        int s = p.survivorsRescued();
        c.lines = {L("The Watcher", "watcher", "So you made it. I remember this moment. I remember it many, many times."),
                   L(YOU, "hero", "Who are you?"),
                   L("The Watcher", "watcher", "An Echo that was never called back. A Mender from a timeline that failed."),
                   L("The Watcher", "watcher", "Chronos waits above. It will raise a shield no single soul can break. You know what to do."),
                   s == 3 ? L("The Watcher", "watcher", "Everyone came home this time. Maybe this time, you will too.")
                          : L("The Watcher", "watcher", "In my timeline, we left people behind. Time remembers who was abandoned.")};
        return c;
    }

    c.lines = {L("???", "", "...")};
    return c;
}

std::vector<std::string> introStory() {
    return {
        "Aurelia was a city that ran on time itself.",
        "At its heart turned the Chrono Core, guarded by an intelligence called Chronos.",
        "Then came the Fracture. The Core shattered, and the city broke into a thousand frozen hours.",
        "Chronos made a choice: if the city could not be saved, it would be preserved. Forever.",
        "Streets froze mid-step. Machines turned on their makers. Time stopped asking permission.",
        "But one device survived the Fracture: an Echo Gauntlet, able to remember five seconds of a life.",
        "And one Mender, waking up in the last place where time still moves.",
    };
}

std::vector<DialogLine> bossLastWords(int bossKind) {
    switch (bossKind) {
    case 0:  // The Warden
        return {
            L("The Warden", "", "THE GATE... STAYS... SHUT. THAT WAS... MY ONLY ORDER."),
            L(YOU, "hero", "Your order expired a long time ago. You can rest now."),
            L(IRIS, "iris", "The city's time anchor is turning again. Well done, Mender. Come home when you're ready."),
        };
    case 1:  // The Paradox
        return {
            L("The Paradox", "", "IN THE OTHER TIMELINE... YOU LOST. I SAW IT."),
            L(YOU, "hero", "Then that timeline needed a better Echo."),
            L(IRIS, "iris", "The lab's anchor is stable. Two down. I can feel the Foundry waking up."),
        };
    default:  // The Forge Warden
        return {
            L("The Forge Warden", "", "I WAS REBUILT... TO BURN FOREVER. WHY... IS IT GETTING COLD?"),
            L(YOU, "hero", "Because the fire is finally allowed to go out."),
            L(IRIS, "iris", "Only the Core remains. Whatever waits there, we face it together."),
        };
    }
}

std::vector<DialogLine> chronosFinalWords() {
    return {
        L("Chronos", "", "WHY... DO YOU PERSIST. I OFFERED YOU AN HOUR THAT WOULD NEVER END."),
        L(YOU, "hero", "An hour that never ends isn't a life. It's a memory with nobody left to remember it."),
        L("Chronos", "", "WITHOUT ME... THE CITY WILL GROW OLD. IT WILL BREAK. IT WILL DIE."),
        L(YOU, "hero", "Maybe. But it'll get to live first."),
        L("Chronos", "", "...THEN LET THE CLOCKS TURN AGAIN, MENDER. I WILL... WATCH."),
    };
}

std::vector<std::string> endingStory(bool trueEnding) {
    if (trueEnding) {
        return {
            "The Core's final gear slid into place, and the frozen hour shattered like glass.",
            "Across Aurelia, a thousand stopped clocks drew breath at once.",
            "Mina finally delivered her letter. Dr. Voss began to rebuild, carefully this time. Dorran lit the furnaces, the safe way.",
            "Because no one was left behind, the timeline held, and the Mender did not have to stay inside it.",
            "Some nights, when the city is quiet, people swear they see a faint teal shimmer walking beside them.",
            "Just an Echo. Coming home.",
            "ENDING: ECHOES HOME",
        };
    }
    return {
        "The Core's final gear slid into place, and the frozen hour shattered like glass.",
        "Time returned to Aurelia, but the seam where it broke would not close on its own.",
        "Someone had to hold it. The Mender stepped into the seam and became an Echo, five seconds wide.",
        "The people who were found woke to a city reborn. The ones who weren't still drift between the hours.",
        "And at the edge of time, a lone ember keeps the clocks turning.",
        "ENDING: LONE EMBER",
        "(Rescue every survivor to change this fate.)",
    };
}

const char* chapterName(int chapter) {
    switch (chapter) {
    case 0: return "Chapter 0 - The Last Sanctuary";
    case 1: return "Chapter 1 - The Silent City";
    case 2: return "Chapter 2 - The Forbidden Lab";
    case 3: return "Chapter 3 - The Molten Foundry";
    default: return "Final Chapter - The Time Core";
    }
}
