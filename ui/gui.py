import os
import subprocess
import tkinter as tk
from tkinter import filedialog

# ---- Optional Drag & Drop ----
try:
    from tkinterdnd2 import DND_FILES, TkinterDnD
    DND_AVAILABLE = True
except ImportError:
    DND_AVAILABLE = False

# ---------------- Paths ----------------
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
BIN_DIR = os.path.abspath(os.path.join(BASE_DIR, "..", "bin"))
COMPRESSOR = os.path.join(BIN_DIR, "compress")
DECOMPRESSOR = os.path.join(BIN_DIR, "decompress")

input_path = ""

# ---------------- Utility ----------------
def file_info(path):
    size = os.path.getsize(path)
    return os.path.basename(path), round(size / 1024, 2), size

def set_status(msg, color="#94A3B8"):
    status_label.config(text=msg, fg=color)

# ---------------- Tooltip ----------------
def add_tooltip(widget, text):
    tip = tk.Label(
        root, text=text,
        bg="#111827", fg="#E5E7EB",
        font=("Segoe UI", 9),
        bd=1, relief="solid"
    )
    tip.place_forget()

    widget.bind("<Enter>", lambda e: tip.place(
        x=e.x_root - root.winfo_x() + 12,
        y=e.y_root - root.winfo_y() + 12
    ))
    widget.bind("<Leave>", lambda e: tip.place_forget())

# ---------------- Shake Animation ----------------
def shake(widget):
    x = widget.winfo_x()
    for dx in (-10, 10, -8, 8, -5, 5, 0):
        widget.place(x=x + dx)
        widget.update()
        widget.after(20)
    widget.place(x=x)

# ---------------- Buttons ----------------
def create_button(parent, text, bg, hover, fg, command):
    btn = tk.Label(
        parent, text=text, bg=bg, fg=fg,
        font=("Segoe UI", 11, "bold"),
        padx=28, pady=12,
        cursor="hand2", relief="raised", bd=2
    )
    btn.bind("<Enter>", lambda e: btn.config(bg=hover))
    btn.bind("<Leave>", lambda e: btn.config(bg=bg))
    btn.bind("<Button-1>", lambda e: command())
    return btn

def disable_button(btn):
    btn.config(bg="#334155", fg="#94A3B8", cursor="arrow")
    btn.unbind("<Button-1>")

def enable_button(btn, bg, hover, fg, command):
    btn.config(bg=bg, fg=fg, cursor="hand2")
    btn.bind("<Enter>", lambda e: btn.config(bg=hover))
    btn.bind("<Leave>", lambda e: btn.config(bg=bg))
    btn.bind("<Button-1>", lambda e: command())

# ---------------- File Handling ----------------
def handle_file(path):
    global input_path
    input_path = path

    name, size_kb, size_bytes = file_info(path)

    before_label.config(
        text=f"📄 File Name: {name}\n📦 Size: {size_kb} KB\n📍 Path:\n{path}"
    )
    after_label.config(text="Output information will appear here")

    disable_button(compress_btn)
    disable_button(decompress_btn)

    if size_bytes == 0:
        set_status("Empty file selected", "#FBBF24")
        after_label.config(text="⚠️ The selected file is empty (0 bytes).")
        return

    if path.endswith(".huff"):
        enable_button(decompress_btn, "#FBBF24", "#F59E0B", "#422006", decompress_file)
        set_status("Compressed file detected — ready to decompress", "#38BDF8")
    else:
        enable_button(compress_btn, "#22C55E", "#16A34A", "#052E16", compress_file)
        set_status("Ready to compress", "#22C55E")

def browse_input():
    path = filedialog.askopenfilename()
    if path:
        handle_file(path)

# ---------------- Compression ----------------
def compress_file():
    global input_path

    if not input_path or os.path.getsize(input_path) == 0:
        shake(compress_btn)
        return

    out = filedialog.asksaveasfilename(defaultextension=".huff")
    if not out:
        return

    set_status("Compressing...", "#FACC15")
    root.update()

    subprocess.run([COMPRESSOR, input_path, out])

    in_name, in_kb, in_bytes = file_info(input_path)
    out_name, out_kb, out_bytes = file_info(out)

    ratio = round((out_bytes / in_bytes) * 100, 2)
    saved = round(100 - ratio, 2)

    after_label.config(
        text=(
            f"🗜️ Compression Successful\n\n"
            f"📄 Original: {in_name} ({in_kb} KB)\n"
            f"🗜️ Compressed: {out_name} ({out_kb} KB)\n\n"
            f"📉 Compression Ratio: {ratio}%\n"
            f"💾 Space Saved: {saved}%"
        )
    )

    input_path = out
    disable_button(compress_btn)
    enable_button(decompress_btn, "#FBBF24", "#F59E0B", "#422006", decompress_file)

    set_status("Compression successful — ready to decompress", "#22C55E")

# ---------------- Decompression ----------------
def decompress_file():
    global input_path

    if not input_path.endswith(".huff"):
        shake(decompress_btn)
        return

    set_status("Decompressing...", "#FACC15")
    root.update()

    result = subprocess.run(
        [DECOMPRESSOR, input_path],
        capture_output=True,
        text=True
    )

    restored = result.stdout.strip()
    name, size_kb, _ = file_info(restored)

    after_label.config(
        text=(
            f"📂 Decompression Successful\n\n"
            f"📄 Restored File: {name}\n"
            f"📦 Size: {size_kb} KB\n"
            f"📍 Path:\n{restored}"
        )
    )

    set_status("Decompression successful", "#22C55E")

# ---------------- GUI ----------------
App = TkinterDnD.Tk if DND_AVAILABLE else tk.Tk
root = App()
root.title("Huffman Compression Tool")
root.geometry("860x640")
root.configure(bg="#020617")
root.resizable(False, False)

tk.Label(
    root, text="Huffman Compression & Decompression",
    font=("Segoe UI", 20, "bold"),
    bg="#020617", fg="#E5E7EB"
).pack(pady=18)

def card():
    return tk.Frame(root, bg="#0F172A", highlightbackground="#1E293B", highlightthickness=1)

input_card = card()
input_card.pack(padx=30, pady=16, fill="x")

browse_btn = create_button(input_card, "📂 Browse File", "#2563EB", "#1D4ED8", "white", browse_input)
browse_btn.pack(pady=14)

before_label = tk.Label(
    input_card, text="No file selected\n(Drag & drop supported)",
    bg="#0F172A", fg="#93C5FD", font=("Segoe UI", 11),
    wraplength=780, justify="left"
)
before_label.pack(padx=18, pady=12, anchor="w")

action_card = card()
action_card.pack(padx=30, pady=16, fill="x")

btn_frame = tk.Frame(action_card, bg="#0F172A")
btn_frame.pack(pady=18)

compress_btn = create_button(btn_frame, "🗜️ Compress", "#22C55E", "#16A34A", "#052E16", compress_file)
compress_btn.grid(row=0, column=0, padx=28)

decompress_btn = create_button(btn_frame, "📂 Decompress", "#FBBF24", "#F59E0B", "#422006", decompress_file)
decompress_btn.grid(row=0, column=1, padx=28)

add_tooltip(decompress_btn, "Only .huff files can be decompressed")

disable_button(compress_btn)
disable_button(decompress_btn)

output_card = card()
output_card.pack(padx=30, pady=16, fill="x")

after_label = tk.Label(
    output_card, text="Output information will appear here",
    bg="#0F172A", fg="#A7F3D0",
    font=("Segoe UI", 11),
    wraplength=780, justify="left"
)
after_label.pack(padx=18, pady=16, anchor="w")

status_label = tk.Label(
    root, text="Ready",
    bg="#020617", fg="#94A3B8",
    font=("Segoe UI", 10), anchor="w", padx=14
)
status_label.pack(side="bottom", fill="x")

root.mainloop()