# -*- coding: utf-8 -*-
"""
MIDI 和弦 + 五线谱 + 键盘可视化 v3
参考 Chordie：双谱表实时记谱 + 调性检测 + Sustain 指示 + 88 键钢琴
"""
import argparse
import threading
import tkinter as tk

import mido

BG         = '#FBFBFD'
PANEL      = '#FFFFFF'
TEXT       = '#1D1D1F'
DIM        = '#6E6E73'
FAINT      = '#AEAEB2'
ACCENT     = '#0071E3'
STAFF      = '#1D1D1F'
KEY_WHITE  = '#FFFFFF'
KEY_WHITE_S = '#E3E3E8'
KEY_BLACK  = '#1D1D1F'
KEY_BLACK_H = '#4A4A4F'
ACTIVE_W   = '#0071E3'
ACTIVE_B   = '#0058B0'
SUSTAIN_W  = '#FF9500'
SUSTAIN_B  = '#C76B00'
PEDAL_ON   = '#34C759'
PEDAL_OFF  = '#D1D1D6'

LINE_GAP = 11
STEP = LINE_GAP / 2
STAFF_W = 470
NOTE_W = 13
NOTE_H = 9
STEM_LEN = 30

NOTE_NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
NOTE_NAMES_FLAT = ['C', 'Db', 'D', 'Eb', 'E', 'F', 'Gb', 'G', 'Ab', 'A', 'Bb', 'B']
PREFER_FLAT = {1, 3, 6, 8, 10}
BLACK_PC = {1, 3, 6, 8, 10}

PC_TO_LETTER = {0: 'C', 2: 'D', 4: 'E', 5: 'F', 7: 'G', 9: 'A', 11: 'B'}
PC_TO_ACC = {1: 'C', 3: 'D', 6: 'F', 8: 'G', 10: 'A'}
LETTER_IDX = {'C': 0, 'D': 1, 'E': 2, 'F': 3, 'G': 4, 'A': 5, 'B': 6}

CHORD_TEMPLATES = {
    '': [0, 4, 7], 'm': [0, 3, 7], 'dim': [0, 3, 6], 'aug': [0, 4, 8],
    'sus2': [0, 2, 7], 'sus4': [0, 5, 7], '5': [0, 7],
    '6': [0, 4, 7, 9], 'm6': [0, 3, 7, 9],
    'maj7': [0, 4, 7, 11], 'm7': [0, 3, 7, 10], '7': [0, 4, 7, 10],
    'm7b5': [0, 3, 6, 10], 'dim7': [0, 3, 6, 9], 'mMaj7': [0, 3, 7, 11],
    'maj7#5': [0, 4, 8, 11], '7sus4': [0, 5, 7, 10],
    'add9': [0, 4, 7, 14], 'madd9': [0, 3, 7, 14],
    '9': [0, 4, 7, 10, 14], 'm9': [0, 3, 7, 10, 14], 'maj9': [0, 4, 7, 11, 14],
    '69': [0, 4, 7, 9, 14], '11': [0, 4, 7, 10, 14, 17], '13': [0, 4, 7, 10, 14, 17, 21],
    # ── 爵士变化属和弦与扩展 ──
    '7alt': [0, 4, 10, 1, 3, 6, 8],
    '7b9#9': [0, 4, 10, 1, 3],
    '7#9': [0, 4, 10, 3],
    '7b9': [0, 4, 10, 1],
    '7#11': [0, 4, 10, 6],
    '7b13': [0, 4, 10, 8],
    'm11': [0, 3, 10, 2, 5],
    'maj7#11': [0, 4, 11, 6],
    'm13': [0, 3, 10, 2, 5, 9],
    '13b9': [0, 4, 10, 1, 9, 2],
    '13#11': [0, 4, 10, 9, 2, 6],
}

# 扩展和弦：实际 voicing 常省略多个音，允许缺 4 个
ALT_LIKE = {'7alt', '13b9', '13#11', '11', 'm11', 'm13', '13',
            '9', 'm9', 'maj9', '69'}

# 属和弦类：纯五音可弹可不弹，不算多余音
DOMINANT = {'7', '9', '11', '13', '7b9', '7#9', '7b9#9', '7#11', '7b13',
            '7alt', '13b9', '13#11', '7sus4', '69'}
PRIORITY = ['', 'm', '7', 'maj7', 'm7', 'sus4', 'sus2', 'dim', 'aug',
            '6', 'm6', 'm7b5', 'dim7', 'mMaj7', '5', 'add9', 'madd9',
            '9', 'm9', 'maj9', '69', '11', '13', '7sus4', 'maj7#5']

QUALITY_CN = {
    '': '大三和弦', 'm': '小三和弦', 'dim': '减三和弦', 'aug': '增三和弦',
    'sus2': '挂二和弦', 'sus4': '挂四和弦', '5': '强力和弦',
    '6': '大六和弦', 'm6': '小六和弦', 'maj7': '大七和弦', 'm7': '小七和弦',
    '7': '属七和弦', 'm7b5': '半减七和弦', 'dim7': '减七和弦',
    'mMaj7': '小大七和弦', 'maj7#5': '增七和弦', '7sus4': '属七挂四',
    'add9': '加九和弦', 'madd9': '小加九和弦', '9': '属九和弦',
    'm9': '小九和弦', 'maj9': '大九和弦', '69': '六九和弦',
    '11': '十一和弦', '13': '十三和弦',
}

MAJOR_PROFILE = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88]
MINOR_PROFILE = [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]


def note_name(pc, prefer_flat=True):
    if prefer_flat and pc in PREFER_FLAT:
        return NOTE_NAMES_FLAT[pc]
    return NOTE_NAMES[pc]


def midi_name(n):
    return note_name(n % 12) + str(n // 12 - 1)


def diatonic_index(note):
    pc = note % 12
    octave = note // 12 - 1
    if pc in PC_TO_LETTER:
        return octave * 7 + LETTER_IDX[PC_TO_LETTER[pc]]
    return octave * 7 + LETTER_IDX[PC_TO_ACC[pc]]


def accidental_of(note):
    return u'\u266f' if (note % 12) in PC_TO_ACC else ''


class NoteState:
    def __init__(self):
        self.held = set()
        self.sustained = set()
        self.pedal_down = False
        self.pc_hist = {}

    def note_on(self, note, vel):
        if vel > 0:
            self.held.add(note)
            self.sustained.discard(note)
            pc = note % 12
            self.pc_hist[pc] = self.pc_hist.get(pc, 0) + 1
        else:
            self.note_off(note)

    def note_off(self, note):
        self.held.discard(note)
        if self.pedal_down:
            self.sustained.add(note)
        else:
            self.sustained.discard(note)

    def cc(self, ctrl, val):
        if ctrl == 64:
            was = self.pedal_down
            self.pedal_down = val >= 64
            if was and not self.pedal_down:
                self.sustained.clear()
        elif ctrl == 123:
            self.held.clear()
            self.sustained.clear()

    def sounding(self):
        return self.held | self.sustained


def analyse_chord(notes):
    """和弦识别：命中音数主导评分，属和弦五音豁免，支持爵士变化和弦。"""
    if not notes:
        return None

    pcs = set(n % 12 for n in notes)
    bass_pc = min(notes) % 12
    best = None

    for root in range(12):
        rel = set((pc - root) % 12 for pc in pcs)
        for suffix, ivs in CHORD_TEMPLATES.items():
            tmpl = set(i % 12 for i in ivs)
            hit = len(tmpl & rel)
            missing = tmpl - rel
            # 属和弦的纯五音可弹可不弹，不算多余音
            extra = {pc for pc in (rel - tmpl)
                     if not (suffix in DOMINANT and pc == 7)}
            max_miss = 4 if suffix in ALT_LIKE else 2

            if extra or len(missing) > max_miss or hit < 2:
                continue

            exact = (not missing and not extra)
            score = (hit * 40
                     + (150 if exact else 0)
                     + (18 if root == bass_pc else 0)
                     - len(missing) * 25)
            if suffix == '7alt':
                score += 8

            if best is None or score > best[0]:
                best = (score, root, suffix, missing, exact, rel)

    if best is None:
        return {'name': '(' + ' '.join(note_name(p) for p in sorted(pcs)) + ')',
                'quality': '', 'cn': '', 'root': None, 'bass': bass_pc,
                'tones': sorted(pcs), 'exact': False}

    _, root, suffix, missing, exact, rel = best

    # 只有三音缺失才标注（五音省略是和声惯例）
    tag = ''
    if not exact:
        if not (3 in rel or 4 in rel):
            tag = '(no3)'

    # 转位用斜杠低音
    slash = '/' + note_name(bass_pc) if bass_pc != root else ''

    return {'name': note_name(root) + suffix + tag + slash,
            'quality': suffix, 'cn': QUALITY_CN.get(suffix, ''),
            'root': root, 'bass': bass_pc,
            'tones': sorted(set(i % 12 for i in CHORD_TEMPLATES[suffix])),
            'exact': bool(exact)}

def detect_key(pc_hist):
    if sum(pc_hist.values()) < 6:
        return 'No Key'
    best = None
    for root in range(12):
        for profile, mode in ((MAJOR_PROFILE, 'Major'), (MINOR_PROFILE, 'Minor')):
            s = sum(pc_hist.get((root + i) % 12, 0) * profile[i] for i in range(12))
            if best is None or s > best[0]:
                best = (s, root, mode)
    if best is None:
        return 'No Key'
    return '%s %s' % (note_name(best[1]), best[2])


class ChordWindow:
    KEYS = {61: (36, 96), 76: (28, 103), 88: (21, 108)}

    def __init__(self, port_name, key_count=88):
        self.state = NoteState()
        self.port_name = port_name
        self.port = None
        self.running = True
        self.history = []
        self.lo, self.hi = self.KEYS.get(key_count, (21, 108))
        self._tb = None
        self._bb = None
        self._cx0 = 0
        self._cx1 = 0

        self.root = tk.Tk()
        self.root.title(u'MIDI \u548c\u5f26\u663e\u793a')
        self.root.geometry('1180x700')
        self.root.minsize(900, 580)
        self.root.configure(bg=BG)
        self.root.attributes('-topmost', True)

        self._key_items = {}
        self._staff_ids = []
        self._last_size = (0, 0)
        self._build()

        self.root.bind('<Escape>', lambda e: self.quit())
        self.root.bind('<Button-1>', self._mv_start)
        self.root.bind('<B1-Motion>', self._mv_do)
        self.root.bind('<Configure>', self._on_cfg)
        self._start_reader()
        self.root.after(40, self._tick)

    def _build(self):
        bar = tk.Frame(self.root, bg=PANEL, height=44)
        bar.pack(fill='x', side='top')
        bar.pack_propagate(False)
        self.key_var = tk.StringVar(value='Key: No Key')
        tk.Label(bar, textvariable=self.key_var, font=('Segoe UI', 13),
                 fg=DIM, bg=PANEL).pack(side='left', padx=18, pady=10)

        body = tk.Frame(self.root, bg=BG)
        body.pack(fill='both', expand=True)

        self.staff = tk.Canvas(body, bg=PANEL, highlightthickness=0,
                               width=STAFF_W + 40)
        self.staff.pack(side='left', fill='y', padx=(14, 0), pady=8)

        right = tk.Frame(body, bg=BG)
        right.pack(side='left', fill='both', expand=True)

        self.chord_var = tk.StringVar(value=u'\u2014')
        self.cn_var = tk.StringVar(value='')
        self.tones_var = tk.StringVar(value='')
        self.notes_var = tk.StringVar(value='')

        tk.Label(right, textvariable=self.chord_var, font=('Segoe UI', 58, 'bold'),
                 fg=ACCENT, bg=BG).pack(pady=(20, 0))
        tk.Label(right, textvariable=self.cn_var, font=('Microsoft YaHei', 14),
                 fg=TEXT, bg=BG).pack()
        tk.Label(right, textvariable=self.tones_var, font=('Consolas', 14),
                 fg=DIM, bg=BG).pack(pady=(6, 0))
        tk.Label(right, textvariable=self.notes_var, font=('Consolas', 12),
                 fg=FAINT, bg=BG).pack(pady=(12, 0))

        self.hist_var = tk.StringVar(value='')
        tk.Label(right, textvariable=self.hist_var, font=('Consolas', 10),
                 fg=FAINT, bg=BG).pack(side='bottom', pady=6)

        sus = tk.Frame(self.root, bg=PANEL, height=34)
        sus.pack(fill='x', side='bottom')
        sus.pack_propagate(False)
        self.sus_cv = tk.Canvas(sus, width=16, height=16, bg=PANEL,
                                highlightthickness=0)
        self.sus_cv.pack(side='left', padx=(20, 8), pady=9)
        self._sus_dot = self.sus_cv.create_oval(2, 2, 14, 14,
                                                 outline=PEDAL_OFF, width=2, fill='')
        self.sus_var = tk.StringVar(value='Sustain')
        tk.Label(sus, textvariable=self.sus_var, font=('Segoe UI', 11),
                 fg=DIM, bg=PANEL).pack(side='left')
        self.port_var = tk.StringVar(value=self.port_name)
        tk.Label(sus, textvariable=self.port_var, font=('Microsoft YaHei', 9),
                 fg=FAINT, bg=PANEL).pack(side='right', padx=16)

        kb = tk.Frame(self.root, bg=BG, height=170)
        kb.pack(fill='x', side='bottom')
        kb.pack_propagate(False)
        self.piano = tk.Canvas(kb, bg=BG, highlightthickness=0)
        self.piano.pack(fill='both', expand=True, padx=12, pady=(4, 6))

    def _mv_start(self, e):
        self._px, self._py = e.x, e.y

    def _mv_do(self, e):
        self.root.geometry('+%d+%d' % (e.x_root - self._px, e.y_root - self._py))

    def _on_cfg(self, e):
        if e.widget is self.root and (e.width, e.height) != self._last_size:
            self._last_size = (e.width, e.height)
            self.root.after(80, self._redraw_all)

    def _redraw_all(self):
        self._draw_staff()
        self._draw_piano()

    def _start_reader(self):
        threading.Thread(target=self._reader, daemon=True).start()

    def _reader(self):
        try:
            self.port = mido.open_input(self.port_name)
        except Exception as ex:
            self.port_var.set(u'\u6253\u5f00\u5931\u8d25: %s' % ex)
            return
        while self.running:
            try:
                for m in self.port.iter_pending():
                    self._on_msg(m)
            except Exception:
                break
            threading.Event().wait(0.003)

    def _on_msg(self, m):
        if m.type == 'note_on':
            self.state.note_on(m.note, m.velocity)
        elif m.type == 'note_off':
            self.state.note_off(m.note)
        elif m.type == 'control_change':
            self.state.cc(m.control, m.value)

    def _draw_staff(self):
        c = self.staff
        c.delete('all')
        self._staff_ids.clear()
        w = c.winfo_width()
        h = c.winfo_height()
        if w < 200 or h < 200:
            return
        cx0, cx1 = 24, w - 24
        tb = h * 0.34
        bb = tb + 7 * LINE_GAP
        self._tb, self._bb = tb, bb
        self._cx0, self._cx1 = cx0, cx1
        for i in range(5):
            y = tb - i * LINE_GAP
            c.create_line(cx0, y, cx1, y, fill=STAFF, width=1.3)
            y2 = bb - i * LINE_GAP
            c.create_line(cx0, y2, cx1, y2, fill=STAFF, width=1.3)
        c.create_text(cx0 + 18, tb - 2 * LINE_GAP, text=u'\U0001D11E',
                      font=('Segoe UI Symbol', 54), fill=STAFF, anchor='center')
        c.create_text(cx0 + 18, bb - 2 * LINE_GAP, text=u'\U0001D122',
                      font=('Segoe UI Symbol', 44), fill=STAFF, anchor='center')

    def _draw_notes(self, notes):
        for iid in self._staff_ids:
            self.staff.delete(iid)
        self._staff_ids.clear()
        if self._tb is None or not notes:
            return
        snotes = sorted(notes)
        base_x = self._cx0 + 165
        span = max(46, (self._cx1 - base_x - 10) / max(1, len(snotes)))
        for i, note in enumerate(snotes):
            d = diatonic_index(note)
            if d >= 28:
                bottom, ref = self._tb, 30
            else:
                bottom, ref = self._bb, 18
            y = bottom - (d - ref) * STEP
            x = base_x + i * span
            if d < ref:
                lv = ref - 2
                while lv >= d:
                    ly = bottom - (lv - ref) * STEP
                    self._staff_ids.append(
                        self.staff.create_line(x - NOTE_W, ly, x + NOTE_W, ly,
                                               fill=STAFF, width=1.1))
                    lv -= 2
            elif d > ref + 8:
                lv = ref + 10
                while lv <= d:
                    ly = bottom - (lv - ref) * STEP
                    self._staff_ids.append(
                        self.staff.create_line(x - NOTE_W, ly, x + NOTE_W, ly,
                                               fill=STAFF, width=1.1))
                    lv += 2
            acc = accidental_of(note)
            if acc:
                self._staff_ids.append(
                    self.staff.create_text(x - NOTE_W - 4, y, text=acc,
                                           font=('Segoe UI Symbol', 13),
                                           fill=STAFF, anchor='e'))
            color = ACTIVE_W if note in self.state.held else SUSTAIN_W
            self._staff_ids.append(
                self.staff.create_oval(x - NOTE_W / 2, y - NOTE_H / 2,
                                       x + NOTE_W / 2, y + NOTE_H / 2,
                                       fill=color, outline=color))
            if d < ref + 4:
                sx = x + NOTE_W / 2 - 1.2
                self._staff_ids.append(
                    self.staff.create_line(sx, y, sx, y - STEM_LEN,
                                           fill=color, width=1.6))
            else:
                sx = x - NOTE_W / 2 + 1.2
                self._staff_ids.append(
                    self.staff.create_line(sx, y, sx, y + STEM_LEN,
                                           fill=color, width=1.6))

    def _draw_piano(self):
        c = self.piano
        c.delete('all')
        self._key_items.clear()
        w = c.winfo_width()
        h = c.winfo_height()
        if w < 200 or h < 60:
            return
        whites = [n for n in range(self.lo, self.hi + 1) if n % 12 not in BLACK_PC]
        ww = w / len(whites)
        bw = ww * 0.58
        bh = h * 0.62
        for i, n in enumerate(whites):
            x0 = i * ww
            x1 = x0 + ww
            body = c.create_rectangle(x0 + 0.5, 0, x1 - 0.5, h,
                                      fill=KEY_WHITE, outline='#C7C7CC', width=1)
            c.create_rectangle(x0 + 1, h - 6, x1 - 1, h - 1,
                               fill=KEY_WHITE_S, outline='')
            self._key_items[n] = ('w', body)
            if n % 12 == 0:
                c.create_text(x0 + ww / 2, h - 14, text='C%d' % (n // 12 - 1),
                              font=('Segoe UI', 8), fill='#8E8E93')
        for i, n in enumerate(whites):
            nxt = n + 1
            if nxt > self.hi or nxt % 12 not in BLACK_PC:
                continue
            cx = (i + 1) * ww
            x0, x1 = cx - bw / 2, cx + bw / 2
            body = c.create_rectangle(x0, 0, x1, bh,
                                      fill=KEY_BLACK, outline='#3A3A3C', width=1)
            c.create_rectangle(x0 + 1.5, 2, x1 - 1.5, bh * 0.18,
                               fill=KEY_BLACK_H, outline='')
            self._key_items[nxt] = ('b', body)
        self._paint_piano()

    def _paint_piano(self):
        for n, (kind, item) in self._key_items.items():
            if n in self.state.held:
                f = ACTIVE_W if kind == 'w' else ACTIVE_B
            elif n in self.state.sustained:
                f = SUSTAIN_W if kind == 'w' else SUSTAIN_B
            else:
                f = KEY_WHITE if kind == 'w' else KEY_BLACK
            self.piano.itemconfig(item, fill=f)

    def _tick(self):
        notes = self.state.sounding()
        info = analyse_chord(notes)
        if info:
            self.chord_var.set(info['name'])
            cn = info['cn']
            if info['root'] is not None and info['bass'] != info['root']:
                cn += u' \u00b7 \u8f6c\u4f4d'
            self.cn_var.set(cn)
            self.tones_var.set('   '.join(note_name(p) for p in info['tones']))
        else:
            self.chord_var.set(u'\u2014')
            self.cn_var.set('')
            self.tones_var.set('')
        self.notes_var.set('  '.join(midi_name(n) for n in sorted(notes)))
        self.key_var.set('Key: ' + detect_key(self.state.pc_hist))
        if self.state.pedal_down:
            self.sus_cv.itemconfig(self._sus_dot, outline=PEDAL_ON)
            self.sus_var.set(u'Sustain  \uff08\u4fdd\u6301 %d \u97f3\uff09'
                             % len(self.state.sustained))
        else:
            self.sus_cv.itemconfig(self._sus_dot, outline=PEDAL_OFF)
            self.sus_var.set('Sustain')
        if info and info['exact']:
            if not self.history or self.history[-1] != info['name']:
                self.history.append(info['name'])
                self.history = self.history[-8:]
                self.hist_var.set(u' \u2192 '.join(self.history))
        self._draw_notes(notes)
        self._paint_piano()
        self.root.after(40, self._tick)

    def quit(self):
        self.running = False
        try:
            if self.port:
                self.port.close()
        except Exception:
            pass
        self.root.destroy()

    def run(self):
        self.root.after(150, self._redraw_all)
        self.root.mainloop()


class DemoWindow(ChordWindow):
    SEQ = [
        ([60, 64, 67], 0), ([57, 60, 64], 0), ([53, 57, 60], 0),
        ([55, 59, 62, 65], 127), ([60, 64, 67, 71], 0), ([57, 60, 64, 68], 0),
        ([62, 66, 69, 73], 127), ([55, 59, 62, 64], 0),
    ]

    def __init__(self, key_count=88):
        super().__init__(u'(\u6f14\u793a)', key_count)
        self._di = 0
        self.root.after(600, self._demo_step)

    def _start_reader(self):
        self.port_var.set(u'\u6f14\u793a\u6a21\u5f0f')

    def _demo_step(self):
        if not self.running:
            return
        notes, pedal = self.SEQ[self._di % len(self.SEQ)]
        self._di += 1
        self.state.held.clear()
        self.state.sustained.clear()
        self.state.pedal_down = pedal >= 64
        for n in notes:
            self.state.note_on(n, 100)
        self.root.after(5000, self._demo_release)

    def _demo_release(self):
        if not self.running:
            return
        for n in list(self.state.held):
            self.state.note_off(n)
        if not self.state.pedal_down:
            self.state.held.clear()
        self.root.after(120, self._demo_step)


def _msg(title, text):
    r = tk.Tk()
    r.title(title)
    r.geometry('480x200')
    r.configure(bg=BG)
    tk.Label(r, text=text, font=('Microsoft YaHei', 11), fg=TEXT, bg=BG,
             wraplength=440, justify='left').pack(pady=26)
    tk.Button(r, text=u'\u786e\u5b9a', command=r.destroy, width=10,
              bg=PANEL, fg=TEXT).pack()
    r.mainloop()


def pick_port(names):
    r = tk.Tk()
    r.title(u'\u9009\u62e9 MIDI \u952e\u76d8')
    r.geometry('540x380')
    r.configure(bg=BG)
    tk.Label(r, text=u'\u9009\u62e9 MIDI \u8f93\u5165\u8bbe\u5907',
             font=('Microsoft YaHei', 13), fg=ACCENT, bg=BG).pack(pady=(18, 10))
    lb = tk.Listbox(r, font=('Consolas', 11), bg=PANEL, fg=TEXT,
                    selectbackground=ACTIVE_W, selectforeground='white',
                    height=10, highlightthickness=0, borderwidth=0,
                    activestyle='none')
    for i, n in enumerate(names):
        lb.insert('end', '  [%d]   %s' % (i, n))
    lb.pack(fill='both', expand=True, padx=20)
    if names:
        lb.selection_set(0)
    res = {'i': None}

    def ok(_=None):
        s = lb.curselection()
        if s:
            res['i'] = s[0]
            r.destroy()

    tk.Button(r, text=u'\u5f00 \u59cb', command=ok, width=14,
              font=('Microsoft YaHei', 11, 'bold'),
              bg=ACCENT, fg='white', activebackground='#0A84FF',
              relief='flat').pack(pady=14)
    lb.bind('<Double-Button-1>', ok)
    r.bind('<Return>', ok)
    r.mainloop()
    return res['i']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', default=None)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--keys', type=int, default=88, choices=[61, 76, 88])
    ap.add_argument('--demo', action='store_true')
    a = ap.parse_args()

    if a.demo:
        DemoWindow(a.keys).run()
        return

    names = mido.get_input_names()
    if not names:
        _msg(u'\u6ca1\u6709\u68c0\u6d4b\u5230 MIDI \u952e\u76d8',
             u'\u6ca1\u6709\u68c0\u6d4b\u5230 MIDI \u8f93\u5165\u8bbe\u5907\u3002\n\n'
             u'\u8bf7\u786e\u8ba4\uff1a\n'
             u'   \u00b7 \u952e\u76d8\u5df2\u7528 USB \u7ebf\u8fde\u597d\u5e76\u5f00\u673a\n'
             u'   \u00b7 \u82e5 Cubase \u5df2\u5360\u7528\u8be5\u8bbe\u5907\uff0c\u53ef\u5148\u5173\u6389\u518d\u8bd5')
        return

    if a.list:
        for i, n in enumerate(names):
            print('[%d] %s' % (i, n))
        return

    if a.port is None:
        i = pick_port(names)
        if i is None:
            return
        port = names[i]
    elif a.port.isdigit():
        port = names[int(a.port)]
    else:
        hit = [n for n in names if a.port.lower() in n.lower()]
        if not hit:
            _msg(u'\u6ca1\u6709\u5339\u914d',
                 u'\u627e\u4e0d\u5230\u5305\u542b \u201c%s\u201d \u7684\u7aef\u53e3\u3002' % a.port)
            return
        port = hit[0]

    print('port: %s    keys: %d' % (port, a.keys))
    ChordWindow(port, a.keys).run()


if __name__ == '__main__':
    main()
