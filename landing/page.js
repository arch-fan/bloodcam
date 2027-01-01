// What moves in the page. Without it there is the same, but still, and with two plain players for the sound.

// While the room changes the statue is over it, and so it does not come apart with it.
const plates = document.querySelector(".plates");
let changing;
new MutationObserver((changes) => {
  if (!changes.some(({ target, oldValue }) => target.hidden !== (oldValue !== null))) return;
  plates.classList.add("changing");
  clearTimeout(changing);
  changing = setTimeout(() => plates.classList.remove("changing"), 1400);
}).observe(plates, { subtree: true, attributeFilter: ["hidden"], attributeOldValue: true });

// Plays what the microphone hears and what Bloodcam leaves of it at once, so that the switch changes it in the same instant.
const player = document.querySelector(".player");
const files = [...player.querySelectorAll("audio")].map((audio) => audio.src);
const wave = player.querySelector(".wave");
const bars = [...wave.children];
const play = player.querySelector(".play");
const sides = [...player.querySelectorAll(".switch button")];

/** When it changes by itself if nobody has done it, in seconds: who only listens hears it too. */
const SHOW = 5;
let context, loading, tracks, gains, sources;
let [began, from, clean, touched, on] = [0, 0, false, false, false];

const load = () => (loading ??= Promise.all(files.map((file) => fetch(file).then((answer) => answer.arrayBuffer()))));
const length = () => tracks?.[0].duration ?? 1;
const now = () => (on && sources ? (((context.currentTime - began) % length()) + length()) % length() : from);

function paint() {
  const place = Math.floor((now() / length()) * bars.length);
  bars.forEach((bar, i) => bar.classList.toggle("gone", i <= place));
}

function choose(what) {
  clean = what;
  const place = (now() / length()) * bars.length;
  // The noise goes from where it sounds to both sides.
  bars.forEach((bar, i) => bar.style.setProperty("--late", `${Math.round(Math.abs(i - place) * 5)}ms`));
  player.classList.toggle("clean", clean);
  sides.forEach((side, i) => side.setAttribute("aria-pressed", (i === 1) === clean));
  gains?.forEach((gain, i) => gain.gain.setTargetAtTime((i === 1) === clean ? 1 : 0, context.currentTime, 0.03));
}

function start() {
  sources = tracks.map((track, i) => {
    const source = context.createBufferSource();
    source.buffer = track;
    source.loop = true;
    source.connect(gains[i]);
    source.start(context.currentTime, from);
    return source;
  });
  began = context.currentTime - from;
}

function stop() {
  from = now();
  sources?.forEach((source) => source.stop());
  sources = null;
}

function state(what) {
  on = what;
  player.classList.toggle("on", on);
  play.setAttribute("aria-label", on ? play.dataset.pause : play.dataset.play);
}

function follow() {
  if (!on) return;
  paint();
  if (!touched && !clean && now() > SHOW) choose(true);
  requestAnimationFrame(follow);
}

play.addEventListener("click", async () => {
  if (on) {
    stop();
    return state(false);
  }
  state(true);
  // So that an iPhone in silence plays it too, as it does with any video.
  if (navigator.audioSession) navigator.audioSession.type = "playback";
  context ??= new AudioContext();
  context.resume();
  tracks ??= await Promise.all((await load()).map((bytes) => context.decodeAudioData(bytes)));
  gains ??= tracks.map((_, i) => {
    const gain = context.createGain();
    gain.gain.value = (i === 1) === clean ? 1 : 0;
    gain.connect(context.destination);
    return gain;
  });
  // It can have been stopped while it came.
  if (!on || sources) return;
  start();
  follow();
});
sides.forEach((side, i) =>
  side.addEventListener("click", () => {
    touched = true;
    choose(i === 1);
  }),
);
wave.addEventListener("click", (event) => {
  const { left, width } = wave.getBoundingClientRect();
  const playing = on && sources;
  if (playing) stop();
  from = Math.max(0, (event.clientX - left) / width) * length();
  if (playing) start();
  player.classList.add("moved");
  paint();
});
player.querySelector(".controls").hidden = false;
player.classList.add("live");

// The sounds come when they are near, and the bars run when they are seen.
const seen = (element, then) => {
  const observer = new IntersectionObserver(
    ([entry]) => {
      if (!entry.isIntersecting) return;
      observer.disconnect();
      then();
    },
    { rootMargin: "0px 0px -15% 0px" },
  );
  observer.observe(element);
};
seen(player, load);
for (const race of document.querySelectorAll(".race")) {
  race.classList.add("ready");
  seen(race, () => race.classList.add("run"));
}
