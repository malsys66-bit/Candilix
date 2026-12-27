// Candilix DJ mapping for the Akai APC Key 25 (original and mk2)
// Copyright (C) 2026 DJ Candilix. GNU GPL version 2 or later.
//
//  Grid, left four columns = deck 1, right four = deck 2
//    row 1 (top)  hotcues 1-4             Shift: delete hotcue
//    row 2        hotcues 5-8             Shift: delete hotcue
//    row 3        loop 1 / 2 / 4 / 8 beats
//    row 4        jump back 4, jump on 4, halve loop, double loop
//    row 5        load, cue, play, sync   Shift + load: eject
//  Knobs          low, mid, high, filter for each deck
//    with Shift   volume, gain, tempo, then crossfader (4) and headphone mix (8)
//  Track 1-8      samplers 1-8            Shift: stop
//  Scene 1-5      library up, down, headphones deck 1, deck 2, sampler panel
//  Record         record the mix          Play: Automix on or off
//  Shift + Stop All Clips stops both decks. On its own it does nothing.

var CandilixAPC = {shift: false, connections: [], lastKnob: {}, mk2: false, relative: true};

CandilixAPC.init = function(id) {
    CandilixAPC.shift = false;
    CandilixAPC.connections = [];
    CandilixAPC.lastKnob = {};
    const model = engine.getSetting("model") || "auto";
    CandilixAPC.mk2 = model === "auto" ? /mk\s*2|mkii/i.test(id || "") : model === "mk2";
    CandilixAPC.relative = (engine.getSetting("knobs") || "relative") === "relative";
    // [idle, active]. The original has green, red and yellow; the mk2 is RGB.
    const c = CandilixAPC.mk2 ?
        {off: 0, green: 21, red: 5, yellow: 13, orange: 9, blue: 45, white: 3} :
        {off: 0, green: 1, red: 3, yellow: 5, orange: 5, blue: 5, white: 1};
    CandilixAPC.colours = c;

    for (let deck = 0; deck < 2; deck++) {
        const g = `[Channel${deck + 1}]`;
        const pad = (row, col) => (4 - row) * 8 + deck * 4 + col;
        for (let i = 0; i < 8; i++) {
            CandilixAPC.led(g, `hotcue_${i + 1}_status`, pad(i >> 2, i % 4), c.off, c.orange);
        }
        [1, 2, 4, 8].forEach((beats, i) =>
            CandilixAPC.led(g, `beatloop_${beats}_enabled`, pad(2, i), c.off, c.green));
        CandilixAPC.led(g, "track_loaded", pad(4, 0), c.off, c.white);
        CandilixAPC.led(g, "cue_indicator", pad(4, 1), c.off, c.red);
        CandilixAPC.led(g, "play_indicator", pad(4, 2), c.off, c.green);
        CandilixAPC.led(g, "sync_enabled", pad(4, 3), c.off, c.blue);
        CandilixAPC.led(g, "pfl", 0x54 + deck, 0, 1);
    }
    for (let i = 0; i < 8; i++) {
        CandilixAPC.led(`[Sampler${i + 1}]`, "play_indicator", 0x40 + i, 0, 1);
    }
    CandilixAPC.led("[Skin]", "show_samplers", 0x56, 0, 1);
};

CandilixAPC.send = function(note, value) {
    // On the mk2 the MIDI channel sets pad brightness; 7 is full.
    const status = CandilixAPC.mk2 && note < 40 ? 0x96 : 0x90;
    midi.sendShortMsg(status, note, value);
};

CandilixAPC.led = function(group, key, note, off, on) {
    const connection = engine.makeConnection(group, key, (value) =>
        CandilixAPC.send(note, value > 0 ? on : off));
    if (connection) {
        CandilixAPC.connections.push(connection);
        connection.trigger();
    }
};

CandilixAPC.shutdown = function() {
    CandilixAPC.connections.forEach((connection) => connection.disconnect());
    for (let note = 0; note < 40; note++) { CandilixAPC.send(note, 0); }
    for (let note = 0x40; note < 0x48; note++) { CandilixAPC.send(note, 0); }
    for (let note = 0x52; note < 0x57; note++) { CandilixAPC.send(note, 0); }
};

CandilixAPC.isPress = (value, status) => (status & 0xF0) === 0x90 && value > 0;

CandilixAPC.shiftButton = function(_channel, _control, value, status) {
    CandilixAPC.shift = CandilixAPC.isPress(value, status);
};

CandilixAPC.pad = function(_channel, note, value, status) {
    const down = CandilixAPC.isPress(value, status) ? 1 : 0;
    const row = 4 - (note >> 3);
    const col = note & 3;
    const g = (note & 7) < 4 ? "[Channel1]" : "[Channel2]";
    if (row < 2) {
        const cue = `hotcue_${row * 4 + col + 1}`;
        if (CandilixAPC.shift && down) {
            engine.setValue(g, `${cue}_clear`, 1);
            engine.setValue(g, `${cue}_clear`, 0);
        } else {
            // always pass the release on, even when Shift went down meanwhile
            engine.setValue(g, `${cue}_activate`, down);
        }
        return;
    }
    if (row === 4 && col === 1) {
        engine.setValue(g, "cue_default", down);
        return;
    }
    if (!down) { return; }
    if (row === 2) {
        CandilixAPC.push(g, `beatloop_${[1, 2, 4, 8][col]}_toggle`);
    } else if (row === 3) {
        CandilixAPC.push(g, ["beatjump_4_backward", "beatjump_4_forward", "loop_halve", "loop_double"][col]);
    } else if (col === 0) {
        CandilixAPC.push(g, CandilixAPC.shift ? "eject" : "LoadSelectedTrack");
    } else {
        script.toggleControl(g, col === 2 ? "play" : "sync_enabled");
    }
};

CandilixAPC.push = function(group, key) {
    engine.setValue(group, key, 1);
    engine.setValue(group, key, 0);
};

CandilixAPC.sampler = function(_channel, note, value, status) {
    if (!CandilixAPC.isPress(value, status)) { return; }
    const g = `[Sampler${note - 0x40 + 1}]`;
    if (CandilixAPC.shift) {
        engine.setValue(g, "play", 0);
    } else if (engine.getValue(g, "track_loaded")) {
        CandilixAPC.push(g, "cue_gotoandplay");
    } else {
        CandilixAPC.push(g, "LoadSelectedTrack");
    }
};

CandilixAPC.button = function(_channel, note, value, status) {
    if (!CandilixAPC.isPress(value, status)) { return; }
    switch (note) {
    case 0x52: CandilixAPC.push("[Library]", "MoveUp"); break;
    case 0x53: CandilixAPC.push("[Library]", "MoveDown"); break;
    case 0x54: script.toggleControl("[Channel1]", "pfl"); break;
    case 0x55: script.toggleControl("[Channel2]", "pfl"); break;
    case 0x56: script.toggleControl("[Skin]", "show_samplers"); break;
    case 0x5B: script.toggleControl("[AutoDJ]", "enabled"); break;
    case 0x5D: CandilixAPC.push("[Recording]", "toggle_recording"); break;
    case 0x51:
        if (CandilixAPC.shift) {
            engine.setValue("[Channel1]", "play", 0);
            engine.setValue("[Channel2]", "play", 0);
        }
        break;
    }
};

CandilixAPC.knobTarget = function(index) {
    const deck = index < 4 ? "[Channel1]" : "[Channel2]";
    const i = index % 4;
    if (CandilixAPC.shift) {
        if (i === 3) { return index === 3 ? ["[Master]", "crossfader"] : ["[Master]", "headMix"]; }
        return [deck, ["volume", "pregain", "rate"][i]];
    }
    return i === 3 ? [`[QuickEffectRack1_${deck}]`, "super1"] :
        [`[EqualizerRack1_${deck}_Effect1]`, `parameter${i + 1}`];
};

CandilixAPC.knob = function(_channel, control, value) {
    const [group, key] = CandilixAPC.knobTarget(control - 0x30);
    if (CandilixAPC.relative) {
        const step = value < 64 ? value : value - 128;
        const now = engine.getParameter(group, key);
        engine.setParameter(group, key, Math.max(0, Math.min(1, now + step / 100)));
        return;
    }
    const target = group + key;
    if (!CandilixAPC.lastKnob[target]) {
        engine.softTakeover(group, key, true);
        CandilixAPC.lastKnob[target] = true;
    }
    engine.setParameter(group, key, value / 127);
};
