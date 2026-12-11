#!/opt/homebrew/bin/python3

import sys
import numpy as np
import matplotlib as mpl
import matplotlib.pyplot as plt

from matplotlib.ticker import MultipleLocator

mpl.rcParams['toolbar'] = 'None'


class MouseNavigation:
    def __init__(self, ax):
        self.ax = ax
        self.panning = False
        self.x0 = None
        self.y0 = None
        self.xlim = None
        self.ylim = None

        self.ax.figure.canvas.mpl_connect('scroll_event', self.zoom)
        self.ax.figure.canvas.mpl_connect('button_press_event', self.begin)
        self.ax.figure.canvas.mpl_connect('button_release_event', self.end)
        self.ax.figure.canvas.mpl_connect('motion_notify_event', self.pan)

    def zoom(self, event):
        if event.inaxes != self.ax:
            return

        base_scale = 1.2
        scale_factor = 1 / base_scale if event.button == 'up' else base_scale

        xlim, ylim = self.ax.get_xlim(), self.ax.get_ylim()

        self.ax.set_xlim([event.xdata - (event.xdata - xlim[0]) * scale_factor,
                          event.xdata + (xlim[1] - event.xdata) * scale_factor])
        self.ax.set_ylim([event.ydata - (event.ydata - ylim[0]) * scale_factor,
                          event.ydata + (ylim[1] - event.ydata) * scale_factor])

        self.ax.figure.canvas.draw_idle()

    def begin(self, event):
        if event.inaxes == self.ax:
            if event.button == 1:
                self.panning = True
                self.x0 = event.x
                self.y0 = event.y
                self.xlim = self.ax.get_xlim()
                self.ylim = self.ax.get_ylim()

    def pan(self, event):
        if event.inaxes == self.ax:
            if self.panning:
                inv = ax.transData.inverted()
                xdata1, ydata1 = inv.transform((event.x, event.y))
                xdata0, ydata0 = inv.transform((self.x0, self.y0))

                dxdata = xdata1 - xdata0
                dydata = ydata1 - ydata0

                self.ax.set_xlim(
                    [self.xlim[0] - dxdata, self.xlim[1] - dxdata])
                self.ax.set_ylim(
                    [self.ylim[0] - dydata, self.ylim[1] - dydata])
                self.ax.figure.canvas.draw_idle()

    def end(self, event):
        if event.inaxes == self.ax:
            self.panning = False

# -------------------------------------------------------------------------------


c = {0: 'yellow', 1: 'magenta', 2: 'cyan', 3: 'green',
     4: 'yellow', 5: 'magenta', 6: 'cyan', 7: 'green'}
s = {0: 'solid', 1: 'solid', 2: 'solid', 3: 'solid',
     4: 'dotted', 5: 'dotted', 6: 'dotted', 7: 'dotted'}
a = {}
for line in sys.stdin:
    values = [float(value) for value in line.split()]

    for i, v in enumerate(values[1:]):
        p = (values[0], v)
        try:
            a[i].append(p)
        except KeyError:
            a[i] = [p]

plt.style.use('dark_background')

fig, ax = plt.subplots()

nav = MouseNavigation(ax)

plt.yticks([-np.pi, -np.pi/2, 0, np.pi/2, np.pi])
# plt.gca().xaxis.set_major_locator(MultipleLocator(45))
plt.grid(alpha=0.25)

for k, v in a.items():
    xs = [p[0] for p in v]
    ys = [p[1] for p in v]
    plt.plot(xs, ys, color=c[k], linestyle=s[k])

plt.tight_layout()
plt.show()
