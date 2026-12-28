import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter
from pathlib import Path

file = Path("pendulum_output.csv")
if not file.exists():
    raise FileNotFoundError("Jalankan program C dahulu; pendulum_output.csv belum ada.")

d = pd.read_csv(file) # Python mengambil data yang sebelumnya dihasilkan oleh C
t = d["time_s"].to_numpy() # Kita mengambil kolom yang dibutuhkan
yg = d["ground_displacement_m"].to_numpy()
theta = d["theta_rad"].to_numpy()
xr = d["relative_displacement_m"].to_numpy()

# Maksimal 500 frame agar GIF tidak terlalu besar.
idxs = np.linspace(0, len(t)-1, min(500, len(t)), dtype=int)
L = 1.0
gain = 25.0  # pembesaran visual saja; grafik memakai data asli

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
ax1.set_title("Animasi skematis pendulum")
ax1.set_xlim(-1.5, 1.5)
ax1.set_ylim(-1.3, 0.4)
ax1.set_aspect("equal")
ax1.grid()
ax2.set_title("Respons terhadap waktu")
ax2.set_xlabel("Waktu (s)")
ax2.set_ylabel("Perpindahan (m)")
ax2.plot(t, yg, label="Gerakan tanah")
ax2.plot(t, xr, label="Simpangan relatif pendulum")
ax2.grid()
ax2.legend()

base, = ax1.plot([], [], lw=4)
rod, = ax1.plot([], [], lw=3)
pivot, = ax1.plot([], [], "ko")
bob, = ax1.plot([], [], "o", ms=12)
marker, = ax2.plot([], [], "ro")
vline = ax2.axvline(t[0], ls="--")
trail, = ax1.plot([], [], "--", alpha=.5)
tx, ty = [], []

def init():
    for obj in (base, rod, pivot, bob, marker, trail):
        obj.set_data([], [])
    vline.set_xdata([t[0], t[0]])
    return base, rod, pivot, bob, marker, vline, trail

def update(k):
    i = idxs[k]
    px = yg[i] * gain
    a = theta[i] * gain
    bx = px + L*np.sin(a)
    by = -L*np.cos(a)
    base.set_data([px-.4, px+.4], [0, 0])
    pivot.set_data([px], [0])
    rod.set_data([px, bx], [0, by])
    bob.set_data([bx], [by])
    tx.append(bx); ty.append(by)
    if len(tx) > 70:
        tx.pop(0); ty.pop(0)
    trail.set_data(tx, ty)
    marker.set_data([t[i]], [xr[i]])
    vline.set_xdata([t[i], t[i]])
    ax1.set_title(f"Pendulum (skema), t = {t[i]:.2f} s")
    return base, rod, pivot, bob, marker, vline, trail

ani = FuncAnimation(fig, update, frames=len(idxs), init_func=init,
                    interval=30, blit=True)
fig.text(.5, .01, "Animasi diperbesar untuk terlihat; grafik kanan memakai data asli.",
         ha="center", fontsize=8)
plt.tight_layout(rect=[0, .04, 1, 1])
fig.savefig("grafik_respons_pendulum.png", dpi=160)
ani.save("animasi_pendulum.gif", writer=PillowWriter(fps=25))
print("Dibuat: grafik_respons_pendulum.png dan animasi_pendulum.gif")
plt.show()
