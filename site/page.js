(() => {
  const { Field, chance, paint, dripField, wordField, loop, reveal, copyButtons, still } = Blood;
  const $ = s => document.querySelector(s);

  // Blood along the top of the page.
  const gore = $(".gore");
  loop(gore, frame => {
    const px = innerWidth <= 640 ? 4 : 6, w = Math.ceil(document.documentElement.clientWidth / px), h = innerWidth <= 640 ? 24 : 22;
    gore.style.width = w * px + "px"; gore.style.height = h * px + "px";
    paint(gore, dripField(w, h, frame));
  });

  // The heart: two quick beats, then a rest.
  const heart = $(".heart");
  loop(heart, frame => {
    const w = 140, h = 64, f = new Field(w, h), b = [1, 0.45, 0.75, 0.3, 0.1, 0, 0, 0, 0][frame % 9];
    const cx = w / 2, cy = h * 0.44, size = h * (0.29 + b * 0.035), halo = h * (0.66 + b * 0.2);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const px = (x - cx) / size, py = (cy - y) / size, k = px * px + py * py - 1;
      if (k * k * k - px * px * py * py * py <= 0) f.put(x, y, Math.max(3 + b * 0.35 - Math.hypot(px + 0.45, py - 0.5) * 1.15, 0.85));
      else {
        const far = Math.sqrt((x - cx) ** 2 * 0.55 + (y - cy) ** 2) / halo;
        if (far < 1) f.put(x, y, (1 - far) * (0.42 + b * 0.16));
      }
    }
    const tip = cy + size * 0.98, at = (frame % 27) / 27;
    f.ball(cx, tip + at * at * (h - tip + 4), 1.9, 3);
    paint(heart, f);
  });

  // The sample meeting is the one in the app's screenshots.
  const LINES = [
    ["Speaker 1", 0, 4.6, "Good morning everyone. The question today is whether we ship the new export on Friday."],
    ["Speaker 2", 5, 13.4, "I would rather wait a week, the import tests still fail on large files, and nobody has looked at the logs."],
    ["Speaker 1", 14, 18.5, "Fair enough. Then let us move it to the following Friday and fix the tests first."],
    ["Speaker 2", 19, 24.4, "works for me. I can go through the logs tomorrow and share what I find."],
    ["Sam", 25, 28, "I will write the release notes and tell the support team about the new date."],
  ];
  const STAGES = ["Checking for signs of life", "Typing the blood: who said what", "Scrubbing in", "Autopsy in progress"];
  const clock = s => `${String(Math.floor(s / 60)).padStart(2, "0")}:${String(Math.floor(s % 60)).padStart(2, "0")}`;
  const op = $("#op"), names = {};
  let seconds = 0, length = 28, work = 0;
  const go = step => { op.dataset.step = step; };

  const write = () => {
    const lines = LINES.filter(l => l[1] < length), name = l => names[l] || l, who = [];
    for (const l of lines) if (!who.includes(name(l[0]))) who.push(name(l[0]));
    const text = `# Export release\n\n- **Date:** 2026-12-28 22:23\n- **Length:** ${clock(length)}\n- **Speakers:** ${who.join(", ")}\n- **Invited:** Sam, Grace Okoro, Theo Lind\n\n## Transcript\n\n`
      + lines.map(l => `**${name(l[0])}** (${clock(l[1])}): ${l[3]}`).join("\n\n");
    const note = $("#note");
    note.textContent = "";
    text.split(/(\*\*[^*]+\*\*)/).forEach(part => {
      if (!part.startsWith("**")) return note.append(part);
      const b = document.createElement("b"); b.textContent = part; note.append(b);
    });
    for (const f of op.querySelectorAll("fieldset")) {
      f.hidden = !lines.some(l => l[0] === f.dataset.label);
      for (const b of f.querySelectorAll("button")) b.setAttribute("aria-pressed", names[f.dataset.label] === b.textContent);
    }
  };

  const level = (mine, t) => {
    if (t < 0) return 0;
    const l = LINES.find(l => t >= l[1] && t < l[2]);
    if (!l || (l[0] === "Sam") !== mine) return 0.02;
    return 0.3 + 0.35 * chance(3, Math.floor(t * 9)) + 0.3 * Math.abs(Math.sin(t * 2.3));
  };
  const tracks = [["#you", true], ["#them", false]].map(([s, mine]) => [$(s), mine]);
  const drawLevels = () => {
    for (const [c, mine] of tracks) {
      const w = innerWidth <= 640 ? 100 : 230, h = 21, f = new Field(w, h), mid = h / 2;
      for (let x = 0; x < w; x++) {
        const half = 0.6 + level(mine, seconds - (w - 1 - x) / w * 14) * (mid - 1);
        for (let y = 0; y < h; y++) { const off = Math.abs(y + 0.5 - mid) / half; if (off <= 1) f.put(x, y, 2.9 - off * 2.5); }
      }
      paint(c, f);
    }
  };
  const tube = $(".tube");
  const drawTube = (part, frame) => {
    const w = 120, h = 9, f = new Field(w, h), full = part * w;
    for (let y = 0; y < h; y++) {
      const slosh = Math.sin(y * 0.8 + frame * 0.7) * 2, shine = y === 1 ? 0.7 : 0;
      for (let x = 0; x < w; x++) {
        const past = x - full - slosh;
        f.put(x, y, part > 0 && past < 0 ? Math.min(2 + shine, 1 - past * 0.14 + shine) : 0.22);
      }
    }
    paint(tube, f);
  };

  const finish = () => { length = Math.max(1, Math.min(28, Math.floor(seconds))); work = 0; go("work"); $("#stage").textContent = STAGES[0]; drawTube(0, 0); };
  let last = 0, frame = 0;
  const run = now => {
    const gone = Math.min((now - last) / 1000, 0.5);
    if (op.dataset.step !== "bleed" && op.dataset.step !== "work") return;
    requestAnimationFrame(run);
    if (gone < 0.08) return;
    last = now; frame++;
    if (op.dataset.step === "bleed") {
      seconds += gone * 2.5;
      $("#clock").textContent = clock(Math.min(seconds, 28));
      drawLevels();
      if (seconds >= 28) finish();
    } else {
      work += gone / 4;
      const text = STAGES[Math.min(STAGES.length - 1, Math.floor(work * STAGES.length))];
      if ($("#stage").textContent !== text) $("#stage").textContent = text;
      drawTube(Math.min(work, 1), frame);
      if (work >= 1) { write(); go("note"); }
    }
  };
  $("#open").addEventListener("click", () => {
    seconds = 0; delete names["Speaker 1"]; delete names["Speaker 2"];
    go("bleed"); drawLevels(); last = performance.now(); requestAnimationFrame(run); $("#stop").focus({ preventScroll: true });
  });
  $("#stop").addEventListener("click", finish);
  $("#again").addEventListener("click", () => { go("idle"); $("#open").focus({ preventScroll: true }); });
  for (const b of op.querySelectorAll("fieldset button")) b.addEventListener("click", () => {
    const label = b.closest("fieldset").dataset.label;
    names[label] = names[label] === b.textContent ? undefined : b.textContent;
    write();
  });
  write();
  go("idle");

  // The stain a meeting leaves, and what its length says about it.
  const stain = $(".stain"), mins = $("#mins");
  const verdict = m => m < 5 ? "Paper cut" : m < 20 ? "Flesh wound" : m < 45 ? "Needed stitches" : m < 90 ? "Major surgery" : "Massacre";
  const bedside = m => m < 1 ? "First cut. You'll feel a slight sting." : m < 15 ? "Pulse is steady. Keep talking."
    : m < 30 ? "Losing blood at a normal rate for a meeting." : m < 60 ? "This could have been an email. It's evidence now."
    : m < 120 ? "Over an hour. Someone fetch a transfusion." : "Legally, this is a hostage situation.";
  const judge = () => {
    const m = +mins.value, harm = Math.sqrt(Math.min(m, 90) / 90), seed = 31, w = 150, h = 100, f = new Field(w, h);
    const cx = w * 0.42, cy = h * 0.42, size = h * (0.09 + harm * 0.25);
    f.ball(cx, cy, size, 2.8);
    for (let i = 0; i < Math.trunc(4 + harm * 8); i++) {
      const turn = chance(seed, i) * 6.283;
      f.ball(cx + Math.cos(turn) * size * 0.8, cy + Math.sin(turn) * size * 0.7, size * (0.3 + chance(seed, i + 40) * 0.4), 2.3);
    }
    for (let i = 0; i < Math.trunc(3 + harm * 34); i++) {
      const turn = (chance(seed, i + 80) - 0.5) * 3.6, far = size * (1.3 + chance(seed, i + 120) * (1.5 + harm * 2.6));
      f.ball(cx + Math.cos(turn) * far * 1.3, cy + Math.sin(turn) * far * 0.8, 0.8 + chance(seed, i + 160) * (0.7 + harm * 1.7), 2.4);
    }
    for (let i = 0; i < Math.trunc(1 + harm * 5); i++) {
      const x = cx + (chance(seed, i + 200) - 0.5) * size * 1.5, long = size * (0.7 + chance(seed, i + 220) * 1.5);
      for (let y = 0; y < long; y++) f.ball(x, cy + y, 1.1, 2);
      f.ball(x, cy + long, 1.7, 2.9);
    }
    paint(stain, f);
    $("#mins-out").textContent = m === 1 ? "1 minute" : `${m} minutes`;
    $("#ruling").textContent = verdict(m);
    $("#bedside").textContent = bedside(m);
  };
  mins.addEventListener("input", judge);
  judge();

  document.fonts.load("700 100px Kinky", "TRAUMA").then(() => {
    const c = $("[data-word]"), draw = wordField(c.dataset.word, 230, 88);
    loop(c, n => paint(c, draw(n)));
  });

  copyButtons();
  reveal(".window img, .intro, .local > *, .pair > *, .verdict > *, .organs > *, .consent > *, .ways > div");
})();
