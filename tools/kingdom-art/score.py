"""王城组曲。离线合成四段独立循环，音符、配器、混响都在这里。"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

import numpy as np

RATE = 16000
TAU = 2 * np.pi
PUBLISH = Path(__file__).resolve().parents[1]/"asset-library/publish.py"
FFMPEG = os.getenv("FFMPEG", "ffmpeg")


def taper(t, length):
    return .5 - .5*np.cos(np.pi*np.clip(t/length, 0, 1))


def noise(t, rng, center, spread):
    freq = np.fft.rfftfreq(len(t), 1/RATE)
    y = np.fft.irfft(np.fft.rfft(rng.normal(size=len(t))) *
                     np.exp(-.5*((freq-center)/spread)**2), n=len(t))
    return y / np.std(y)


class Ensemble:
    def __init__(self, tempo, bars, seed):
        self.rng = np.random.default_rng(seed)
        self.beat = 60/tempo
        self.bus = np.zeros(round(RATE * self.beat * 4 * bars))

    def place(self, at, signal):
        start = round(RATE*at) % len(self.bus)
        n = min(len(signal), len(self.bus)-start)
        self.bus[start:start+n] += signal[:n]
        self.bus[:len(signal)-n] += signal[n:]

    def note(self, instrument, at, pitch, beats, gain):
        rng = self.rng
        fundamental = 440 * 2**((pitch-69)/12)
        attack, release, sections, harmonics = {
            "strings": (.19, .46, 5, 11),
            "choir": (.32, .58, 5, 14),
            "horn": (.096, .23, 3, 10),
            "spiccato": (.025, .084, 3, 12),
            "flute": (.058, .135, 2, 5),
            "harp": (.004, .54, 2, 7),
        }[instrument]
        duration = self.beat * beats
        t = np.arange(round((duration+release)*RATE))/RATE
        y = np.zeros_like(t)
        envelope = taper(t, min(attack, duration*.46))*taper(t[-1]-t, release)
        for _ in range(sections):
            f = fundamental * 2**(rng.normal(0, 4 if sections > 2 else 1.7)/1200)
            vibrato = .00016 if instrument == "harp" else .0032
            energy = .85+.15*np.sin(TAU*(rng.uniform(.6, 1.4)*t+rng.random()))
            bend = vibrato*np.sin(TAU*(rng.uniform(4, 5.8)*t+rng.random()))*taper(t,.28)
            if instrument == "horn":
                bend -= .017*np.exp(-t*22)
            phase = TAU * (np.cumsum(1+bend)*f/RATE + rng.random())
            voice = np.zeros_like(y)
            for h in range(1, min(harmonics, int(7040/f))+1):
                if instrument == "choir":
                    # 从圆唇母音过渡到明亮母音。
                    formant = 580+150*taper(t,1.5)
                    weight = (.48/h + .52*np.exp(-((h*f-formant)/165)**2)
                              + .22*np.exp(-((h*f-1120)/210)**2)) / h**.34
                elif instrument == "harp":
                    weight = np.exp(-t*(1.48+.76*h)) / h**1.13
                elif instrument == "horn":
                    weight = (1+.68*np.exp(-((h*f-575)/340)**2))*np.exp(-.104*h) / h**.69
                elif instrument == "flute":
                    weight = [1, .28, .096, .033, .018][h-1]
                else:
                    weight = (1+.38*np.cos(h*f/110))*np.exp(-h*f/2750)/h**.96
                    if instrument == "spiccato":
                        weight *= np.exp(-t*(5+h*.39))
                voice += weight*np.sin(phase*h+rng.uniform(-.42,.42))
            y += voice * energy
        y /= np.sqrt(sections)
        if instrument in ("flute", "spiccato", "harp"):
            y += noise(t, rng, 2580, 880)*(.056 if instrument == "flute" else .24*np.exp(-t*35))
        self.place(at*self.beat+rng.uniform(-.012,.012), y*envelope*gain*rng.uniform(.89,1.08))

    def drum(self, at, base, gain):
        rng = self.rng
        t = np.arange(RATE)/RATE
        y = np.zeros_like(t)
        for h, level in [(1,1), (1.57,.42), (2.11,.29), (3.39,.17)]:
            y += level*np.sin(TAU*h*base*(t+.012*(1-np.exp(-t*80))))*np.exp(-t*(4.9+2*h))
        y += .59*noise(t,rng,292,198)*np.exp(-t*19)+.33*noise(t,rng,1800,1210)*np.exp(-t*49)
        self.place(self.beat*at, gain*y*taper(t,.003)*taper(1-t,.16))

    def wash(self, at, gain):
        t = np.arange(RATE*2)/RATE
        y = noise(t,self.rng,5040,1580)+.72*noise(t,self.rng,1270,640)
        env = taper(t,.69)*np.exp(-np.maximum(0,t-.69)*4.8)*taper(2-t,.25)
        self.place(self.beat*at-.69, gain*y*env)

    def render(self, path):
        # 用周期卷积把最后一小节的厅堂余响接到第一拍。低频保持直接声。
        n = len(self.bus)
        t = np.arange(n)/RATE
        freq = np.fft.rfftfreq(n, 1/RATE)
        hall = self.rng.normal(size=n)*np.exp(-t*3.3)*taper(t,.061)
        room = np.fft.rfft(hall/np.linalg.norm(hall)) / (1+(freq/3400)**2)
        mix = np.fft.rfft(self.bus)*(1+.57*room)*(1-np.exp(-(freq/49)**4))
        y = np.fft.irfft(mix, n=n)
        y = .84*np.tanh(y/np.std(y)*.26)
        assert len(y)*2 <= 1048576
        subprocess.run([FFMPEG, "-loglevel", "error", "-y", "-f", "f32le", "-ar", str(RATE),
                        "-ac", "1", "-i", "-", "-c:a", "libvorbis", "-q:a", "4",
                        "-fflags", "+bitexact", "-flags:a", "+bitexact", str(path)],
                       input=y.astype("<f4").tobytes(), check=True)
        print(path.stem, n/RATE, path.stat().st_size, flush=True)


# 低音与中声部单独安排，给主旋律留出空间。
CHORDS = {
    "d": (38, 53, 57, 62), "D": (38, 52, 57, 65), "b": (34, 53, 58, 62),
    "g": (31, 50, 58, 65), "G": (31, 50, 59, 64), "c": (36, 52, 55, 62),
    "a": (33, 52, 57, 60), "A": (33, 52, 57, 61), "f": (29, 53, 57, 60),
    "e": (39, 51, 58, 67), "s": (33, 52, 55, 62), "B": (34, 50, 57, 65),
}


def arrange(folder, name, tempo, harmony, phrases, seed):
    city = name == "citadel"
    watch = name == "sentries"
    boss = name == "crown"
    band = Ensemble(tempo, len(harmony), seed)
    for bar, symbol in enumerate(harmony):
        t = 4*bar
        bass, lo, mid, high = CHORDS[symbol]
        band.note("strings", t, bass, 3.79, .39)
        band.note("strings", t+.04, bass+12, 3.45, .21)
        for pitch in (lo, mid, high):
            band.note("strings", t, pitch, 3.58, .151 if city else .192)
        if boss or (bar%8 in (0,1,4,5,6) and not watch):
            for pitch in (mid, high):
                band.note("choir", t, pitch+12, 3.3, .19 if city else .25)
        if city:
            steps = (lo, mid, high+12, mid+12, lo+12, high, mid+12, high+12)
            for j in ([0,1,2,4,6] if bar%2 else [0,1,3,4,5,7]):
                band.note("harp", t+j/2, steps[j], 1.42, .45 if not j else .31)
            if bar in (3, 7, 11):
                band.wash(t+4, .038)
        else:
            steps = [bass+12, lo, mid, high, lo, mid, bass+12, high]
            rhythm = [0,2,3,5,6] if watch else [0,1,3,4,6,7]
            for j in (range(8) if boss else rhythm):
                band.note("spiccato", t+j*.5, steps[(j+bar%2)%8], .39, .47 if j%2==0 else .29)
            if watch:
                for j in (0,1.5,3):
                    band.note("harp", t+j, [lo,mid,high][int(j)%3]+12, .62,.31)
            for j in ([0,2.5] if watch else [0,1.5,2.75] if boss else [0,2]):
                band.drum(t+j, 66 if not j else 92, .88 if not j else .54)
            if bar%2 or boss:
                for j in (3,3.5,3.75) if bar%4==3 else (1,3):
                    band.drum(t+j, 136 if watch else 109, .45)
            if bar%4 == 0:
                band.wash(t,.09)
            if boss or bar%4 in (0,3):
                band.note("horn", t, bass+12, 1.36, .31)
        for beat, pitch, length in phrases[bar]:
            band.note("flute" if city or watch else "horn", t+beat, pitch, length, .43 if city else .38)
            if not watch and bar >= len(harmony)//2:
                band.note("strings", t+beat, pitch+(12 if not city else -12), length, .18)
    band.render(folder/(name+".ogg"))


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as stage:
        out = Path(stage)
        arrange(out, "citadel", 90, "DbcfGdgsBcgA", [
            [(1,76,1.35),(2.5,77,.36),(3,81,.74)], [(0,74,2.53),(3.5,69,.4)],
            [(0,72,1.4),(1.5,76,.39),(2,74,1.14)], [(0,69,2.3)],
            [(0,71,.84),(1,74,1.3),(2.5,79,1.3)], [(.5,77,.89),(1.5,76,.35),(2,74,1.62)],
            [(0,70,1.12),(2,69,.45),(2.5,67,1)], [(1,64,1.6)],
            [(.5,69,.38),(1,74,1.1),(2.5,77,1.25)], [(0,79,1.6),(2,76,.85),(3,74,.82)],
            [(0,70,1.7),(2,69,.41),(2.5,67,1.1)], [(0,69,1.5),(2.5,73,.8)]], 470)
        arrange(out, "vigil", 128, "dbGcdBgsfcgdBcsA", [
            [(0,62,1.23),(1.5,69,1),(3,65,.66)], [(0,65,1.6),(2.5,62,1.24)],
            [(1,67,.78),(2,71,1.42)], [(0,72,1.83),(2.5,67,.88)],
            [(0,69,1.25),(1.5,74,1.28),(3,72,.55)], [(0,69,2.42)],
            [(0,67,.9),(1,65,.7),(2,62,1.46)], [(0,64,2.11)],
            [(0,65,.7),(1,69,1.1),(2.5,72,1)], [(0,76,1.58),(2,74,1.65)],
            [(0,70,1.26),(1.5,69,.71),(3,67,.74)], [(0,65,2.21)],
            [(.5,62,.7),(1.5,65,1.1),(3,69,.7)], [(0,67,1.53),(2,64,1.4)],
            [(0,62,1.12),(1.5,64,.64),(2.5,67,1.1)], [(0,61,1.87)]], 735)
        arrange(out, "sentries", 96, "dagbDcsAbgaD", [
            [(1.5,69,.48),(2,74,1.44)], [(0,72,.95),(2.5,69,.96)],
            [(0,67,1.86),(3,70,.65)], [(0,65,2.13)],
            [(1,69,.6),(2,76,1.33)], [(0,74,1.28),(1.5,72,.64),(3,67,.72)],
            [(0,64,2)], [(2,61,1.5)],
            [(.5,65,.51),(1.5,70,.92),(3,74,.73)], [(0,67,2.02)],
            [(1,64,.8),(2,69,.78),(3,72,.57)], [(0,74,1.66)]], 156)
        arrange(out, "crown", 144, "dedbgeAAdgbedcsA", [
            [(0,50,1.19),(1.5,57,.68),(3,62,.74)], [(0,63,2.35)],
            [(.5,62,1.14),(2,57,1.66)], [(0,53,1.59),(2,58,1.15)],
            [(0,55,.83),(1,62,1.61)], [(0,63,1.53),(2,58,1.52)],
            [(0,57,.75),(1,61,.7),(2,64,1.72)], [(0,69,1.11),(1.5,64,.96)],
            [(0,62,1.24),(1.5,69,.96),(3,74,.66)], [(0,70,2.07),(3,67,.72)],
            [(0,65,1.16),(1.5,62,1.08)], [(0,63,1.44),(2,55,1.28)],
            [(.5,57,.73),(1.5,62,.72),(2.5,65,1.26)], [(0,64,1.6),(2,60,1.53)],
            [(0,62,.81),(1,67,1.63)], [(0,61,1.66),(2.5,57,.82)]], 940)
        subprocess.run([sys.executable, str(PUBLISH), stage, "--family", "audio", "--source", "score", "--how",
                        "由 `python3 tools/kingdom-art/score.py` 合成，曲谱、配器和随机种子写在脚本中。"], check=True)
