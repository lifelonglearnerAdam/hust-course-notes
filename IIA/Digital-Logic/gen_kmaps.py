from pathlib import Path

OUT = Path(r"D:\01_Courses\IIA\EE141\homework\kmaps")
OUT.mkdir(parents=True, exist_ok=True)


def kmap_svg(title, cells, loops=None, vars_row="AB", vars_col="CD"):
    """cells: dict[(cd, ab)] = text ('1','0','a','b','')
    loops: list of (label, [(cd,ab), ...], color)
    cd/ab in {'00','01','11','10'}
    """
    col_order = ["00", "01", "11", "10"]
    row_order = ["00", "01", "11", "10"]
    cell = 56
    left = 72
    top = 72
    w = left + 4 * cell + 40
    h = top + 4 * cell + 70

    def cx(ab):
        return left + col_order.index(ab) * cell

    def cy(cd):
        return top + row_order.index(cd) * cell

    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">',
        f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
        f'<text x="{w/2}" y="22" text-anchor="middle" font-size="15" font-family="Segoe UI,PingFang SC,Microsoft YaHei,sans-serif" fill="#1a1a1a">{title}</text>',
        # axis labels
        f'<text x="{left-38}" y="{top-38}" font-size="16" font-family="Segoe UI,PingFang SC,Microsoft YaHei,sans-serif" fill="#333">{vars_col}\\{vars_row}</text>',
        f'<text x="{left + 2*cell}" y="{top-12}" text-anchor="middle" font-size="14" font-family="Segoe UI,PingFang SC,Microsoft YaHei,sans-serif" fill="#333">{vars_row[0]}{vars_row[1]}</text>',
        f'<text x="{left-28}" y="{top + 2*cell}" text-anchor="middle" font-size="14" font-family="Segoe UI,PingFang SC,Microsoft YaHei,sans-serif" fill="#333">{vars_col[0]}{vars_col[1]}</text>',
    ]

    for j, ab in enumerate(col_order):
        parts.append(
            f'<text x="{cx(ab)+cell/2}" y="{top-2}" text-anchor="middle" font-size="13" font-family="Segoe UI,Consolas,sans-serif" fill="#444">{ab}</text>'
        )
    for i, cd in enumerate(row_order):
        parts.append(
            f'<text x="{left-12}" y="{cy(cd)+cell/2+5}" text-anchor="middle" font-size="13" font-family="Segoe UI,Consolas,sans-serif" fill="#444">{cd}</text>'
        )

    # grid
    for i in range(5):
        y = top + i * cell
        parts.append(
            f'<line x1="{left}" y1="{y}" x2="{left+4*cell}" y2="{y}" stroke="#222" stroke-width="1.4"/>'
        )
    for j in range(5):
        x = left + j * cell
        parts.append(
            f'<line x1="{x}" y1="{top}" x2="{x}" y2="{top+4*cell}" stroke="#222" stroke-width="1.4"/>'
        )

    # loops (draw as rounded rects first, semi-transparent)
    colors = ["#e74c3c", "#2980b9", "#27ae60", "#8e44ad", "#d35400"]
    if loops:
        for k, (label, group, *rest) in enumerate(loops):
            color = rest[0] if rest else colors[k % len(colors)]
            rcs = [row_order.index(cd) for cd, ab in group]
            ccs = [col_order.index(ab) for cd, ab in group]
            # simple bounding box (not wrapping-aware; we handle wrap specially)
            rmin, rmax = min(rcs), max(rcs)
            cmin, cmax = min(ccs), max(ccs)
            cols_in = set(ccs)
            y0 = top + rmin * cell + 2
            hh = (rmax - rmin + 1) * cell - 4

            def add_rect(x0, ww):
                parts.append(
                    f'<rect x="{x0}" y="{y0}" width="{ww}" height="{hh}" rx="14" fill="{color}" fill-opacity="0.12" stroke="{color}" stroke-width="2.2"/>'
                )

            # wrap-around columns 00 and 10 (indices 0 and 3): draw left+right strips
            if cols_in == {0, 3} and cmax - cmin == 3:
                add_rect(left + 2, cell - 4)
                add_rect(left + 3 * cell + 2, cell - 4)
                lx = left + 10
                ly = y0 + 16
            elif cols_in == {0, 1, 2, 3}:
                add_rect(left + 2, 4 * cell - 4)
                lx = left + 10
                ly = y0 + 16
            else:
                add_rect(left + cmin * cell + 2, (cmax - cmin + 1) * cell - 4)
                lx = left + cmin * cell + 10
                ly = y0 + 16

            parts.append(
                f'<text x="{lx}" y="{ly}" font-size="11" font-family="Segoe UI,Consolas,sans-serif" fill="{color}">{label}</text>'
            )

    # cell contents
    for cd in row_order:
        for ab in col_order:
            val = cells.get((cd, ab), "")
            x = cx(ab) + cell / 2
            y = cy(cd) + cell / 2 + 5
            color = "#111"
            if val in ("0",):
                color = "#bbb"
            if val in ("a", "b"):
                color = "#c0392b"
            parts.append(
                f'<text x="{x}" y="{y}" text-anchor="middle" font-size="18" font-family="Segoe UI,Consolas,sans-serif" fill="{color}" font-weight="600">{val}</text>'
            )

    parts.append("</svg>")
    return "\n".join(parts)


# ---------- Q5(1) ----------
# minterms 0,1,2,3,4,5,10,11,12,13,14,15
cells1 = {
    ("00", "00"): "1", ("00", "01"): "1", ("00", "11"): "1", ("00", "10"): "0",
    ("01", "00"): "1", ("01", "01"): "1", ("01", "11"): "1", ("01", "10"): "0",
    ("11", "00"): "1", ("11", "01"): "0", ("11", "11"): "1", ("11", "10"): "1",
    ("10", "00"): "1", ("10", "01"): "0", ("10", "11"): "1", ("10", "10"): "1",
}
loops1 = [
    ("A'C'", [("00", "00"), ("00", "01"), ("01", "00"), ("01", "01")], "#e74c3c"),
    ("B'C", [("11", "00"), ("11", "10"), ("10", "00"), ("10", "10")], "#2980b9"),
    ("AB", [("00", "11"), ("01", "11"), ("11", "11"), ("10", "11")], "#27ae60"),
]
(OUT / "q5_1_sop.svg").write_text(
    kmap_svg("第5题(1) 卡诺图 · 最简与-或：A'C' + B'C + AB", cells1, loops1),
    encoding="utf-8",
)

loops1p = [
    ("AB'C'", [("00", "10"), ("01", "10")], "#e74c3c"),
    ("A'BC", [("11", "01"), ("10", "01")], "#2980b9"),
]
cells1z = {
    ("00", "00"): "1", ("00", "01"): "1", ("00", "11"): "1", ("00", "10"): "0",
    ("01", "00"): "1", ("01", "01"): "1", ("01", "11"): "1", ("01", "10"): "0",
    ("11", "00"): "1", ("11", "01"): "0", ("11", "11"): "1", ("11", "10"): "1",
    ("10", "00"): "1", ("10", "01"): "0", ("10", "11"): "1", ("10", "10"): "1",
}
(OUT / "q5_1_pos.svg").write_text(
    kmap_svg("第5题(1) 卡诺图 · 最简或-与：(A+B'+C')(A'+B+C)  [圈0]", cells1z, loops1p),
    encoding="utf-8",
)

# ---------- Q5(2) ----------
# F = B+D, 1s at 1,3,4,5,6,7,9,11,12,13,14,15
cells2 = {
    ("00", "00"): "0", ("00", "01"): "1", ("00", "11"): "1", ("00", "10"): "0",
    ("01", "00"): "1", ("01", "01"): "1", ("01", "11"): "1", ("01", "10"): "1",
    ("11", "00"): "1", ("11", "01"): "1", ("11", "11"): "1", ("11", "10"): "1",
    ("10", "00"): "0", ("10", "01"): "1", ("10", "11"): "1", ("10", "10"): "0",
}
# groups: B (two 8? actually B is cols 01,11); D is rows 01,11
# B=1: cols AB=01 and AB=11, all rows → 8 cells
# D=1: rows CD=01 and CD=11, all cols → 8 cells
loops2 = [
    ("B", [("00", "01"), ("00", "11"), ("01", "01"), ("01", "11"),
           ("11", "01"), ("11", "11"), ("10", "01"), ("10", "11")], "#e74c3c"),
    ("D", [("01", "00"), ("01", "01"), ("01", "11"), ("01", "10"),
           ("11", "00"), ("11", "01"), ("11", "11"), ("11", "10")], "#2980b9"),
]
(OUT / "q5_2_sop.svg").write_text(
    kmap_svg("第5题(2) 卡诺图 · 最简与-或：B + D", cells2, loops2),
    encoding="utf-8",
)

# ---------- Q6 given map ----------
cells6 = {
    ("00", "00"): "1", ("00", "01"): "0", ("00", "11"): "b", ("00", "10"): "1",
    ("01", "00"): "1", ("01", "01"): "0", ("01", "11"): "1", ("01", "10"): "1",
    ("11", "00"): "0", ("11", "01"): "0", ("11", "11"): "0", ("11", "10"): "0",
    ("10", "00"): "1", ("10", "01"): "1", ("10", "11"): "1", ("10", "10"): "a",
}
(OUT / "q6_given.svg").write_text(
    kmap_svg("第6题 原卡诺图（a、b 为参数）", cells6, None),
    encoding="utf-8",
)

# Q6 best case a=1,b=1
cells6b = {
    ("00", "00"): "1", ("00", "01"): "0", ("00", "11"): "1", ("00", "10"): "1",
    ("01", "00"): "1", ("01", "01"): "0", ("01", "11"): "1", ("01", "10"): "1",
    ("11", "00"): "0", ("11", "01"): "0", ("11", "11"): "0", ("11", "10"): "0",
    ("10", "00"): "1", ("10", "01"): "1", ("10", "11"): "1", ("10", "10"): "1",
}
loops6b = [
    ("B'C'", [("00", "00"), ("00", "10"), ("01", "00"), ("01", "10")], "#e74c3c"),
    ("CD'", [("10", "00"), ("10", "01"), ("10", "11"), ("10", "10")], "#2980b9"),
    ("AC'", [("00", "11"), ("00", "10"), ("01", "11"), ("01", "10")], "#27ae60"),
]
(OUT / "q6_a1b1.svg").write_text(
    kmap_svg("第6题 最优情形 a=1,b=1 · F = B'C' + CD' + AC'", cells6b, loops6b),
    encoding="utf-8",
)

# Q6 a=1,b=0
cells6c = {
    ("00", "00"): "1", ("00", "01"): "0", ("00", "11"): "0", ("00", "10"): "1",
    ("01", "00"): "1", ("01", "01"): "0", ("01", "11"): "1", ("01", "10"): "1",
    ("11", "00"): "0", ("11", "01"): "0", ("11", "11"): "0", ("11", "10"): "0",
    ("10", "00"): "1", ("10", "01"): "1", ("10", "11"): "1", ("10", "10"): "1",
}
loops6c = [
    ("B'C'", [("00", "00"), ("00", "10"), ("01", "00"), ("01", "10")], "#e74c3c"),
    ("CD'", [("10", "00"), ("10", "01"), ("10", "11"), ("10", "10")], "#2980b9"),
    ("AC'D", [("01", "11"), ("01", "10")], "#27ae60"),
]
(OUT / "q6_a1b0.svg").write_text(
    kmap_svg("第6题 b=ā 且 a=1,b=0 · F = B'C' + CD' + AC'D", cells6c, loops6c),
    encoding="utf-8",
)

print("wrote", list(OUT.glob("*.svg")))
