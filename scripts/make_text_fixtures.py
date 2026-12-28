#!/usr/bin/env python3
"""Write the PDF files used by the extract-text tests.

Usage: make_text_fixtures.py [<output directory>]

The output directory defaults to tests/fixtures/text. The files are committed,
so this only has to be run to change or add one.
"""

import sys
import zlib
from pathlib import Path

HELVETICA = "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>"


def stream(data, entries="", compress=False):
    data = data if isinstance(data, bytes) else data.encode("latin-1")
    if compress:
        data = zlib.compress(data)
        entries += " /Filter /FlateDecode"
    return f"<< /Length {len(data)} {entries} >>\nstream\n".encode("latin-1") + data + b"\nendstream"


def write_pdf(path, objects):
    """Write objects numbered from 1. The first one has to be the catalog."""
    result = b"%PDF-1.7\n%\xe2\xe3\xcf\xd3\n"
    offsets = []
    for number, body in enumerate(objects, 1):
        body = body if isinstance(body, bytes) else body.encode("latin-1")
        offsets.append(len(result))
        result += f"{number} 0 obj\n".encode() + body + b"\nendobj\n"

    xref = len(result)
    result += f"xref\n0 {len(objects) + 1}\n0000000000 65535 f \n".encode()
    for offset in offsets:
        result += f"{offset:010} 00000 n \n".encode()
    result += f"trailer\n<< /Size {len(objects) + 1} /Root 1 0 R >>\nstartxref\n{xref}\n%%EOF\n".encode()
    path.write_bytes(result)
    print(f"wrote {path}")


def page(path, content, fonts, extra=(), resources="", attributes="", compress=False):
    """Write a single page. Objects 1 to 4 are fixed, extra objects start at 5."""
    write_pdf(path, [
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 300 200] /Contents 4 0 R {attributes}\n"
        f"/Resources << /Font << {fonts} >> {resources} >> >>",
        stream(content, compress=compress),
        *extra,
    ])


def cmap(body, codespace="<0000> <FFFF>"):
    return ("/CIDInit /ProcSet findresource begin\n12 dict begin\nbegincmap\n"
            "/CMapName /Test def\n/CMapType 2 def\n"
            f"1 begincodespacerange\n{codespace}\nendcodespacerange\n{body}\n"
            "endcmap\nend\nend\n")


def main():
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent.parent / "tests" / "fixtures" / "text"
    output.mkdir(parents=True, exist_ok=True)

    # A standard font without widths: word gaps must come from the built-in metrics
    page(output / "standard_font.pdf",
         "BT /F1 12 Tf 20 150 Td (Hello) Tj 30.68 0 Td (world) Tj\n"
         "-30.68 -14 Td (caf\\351 \\200 5 \\223quoted\\224) Tj\n"
         "14 TL T* (next line) Tj (moved down) ' 1 0 (spaced out) \" ET",
         f"/F1 {HELVETICA}", compress=True)

    page(output / "differences.pdf",
         "BT /F1 12 Tf 20 150 Td <010203 20 0405> Tj ET",
         "/F1 << /Type /Font /Subtype /Type1 /BaseFont /ABCDEF+Custom /FirstChar 0 /LastChar 32\n"
         "/Widths [" + "500 " * 33 + "]\n"
         "/Encoding << /Type /Encoding /Differences [1 /Zcaron /uni20AC /f_f_i 4 /a.sc /g99] >> >>")

    # The CMap wins over the encoding, which is still used where the map has no entry
    page(output / "to_unicode_simple.pdf",
         "BT /F1 12 Tf 20 150 Td (abc) Tj ET",
         "/F1 << /Type /Font /Subtype /TrueType /BaseFont /ABCDEF+Custom /FirstChar 97 /LastChar 99\n"
         "/Widths [500 500 500] /ToUnicode 5 0 R >>",
         [stream(cmap("2 beginbfchar\n<61> <0058>\n<62> <00660069>\nendbfchar", "<00> <FF>"))])

    page(output / "identity_h.pdf",
         "BT /F1 12 Tf 20 150 Td [<00010002> -300 <00030004>] TJ ET",
         "/F1 << /Type /Font /Subtype /Type0 /BaseFont /ABCDEF+Custom /Encoding /Identity-H\n"
         "/DescendantFonts [5 0 R] /ToUnicode 6 0 R >>",
         ["<< /Type /Font /Subtype /CIDFontType2 /BaseFont /ABCDEF+Custom /DW 1000\n"
          "/CIDSystemInfo << /Registry (Adobe) /Ordering (Identity) /Supplement 0 >>\n"
          "/W [1 [600 550] 3 4 500] >>",
          stream(cmap("1 beginbfrange\n<0001> <0003> <0416>\nendbfrange\n"
                      "1 beginbfchar\n<0004> <D83DDE00>\nendbfchar"))])

    page(output / "unicode_cmap.pdf",
         "BT /F1 12 Tf 20 150 Td <65E5672C 8A9E> Tj ET BT /F2 12 Tf 250 150 Td <7E3166F8> Tj ET",
         " ".join(f"/F{index} << /Type /Font /Subtype /Type0 /BaseFont /Mincho /Encoding /UniJIS-UCS2-{mode}\n"
                  "/DescendantFonts [5 0 R] >>" for index, mode in ((1, "H"), (2, "V"))),
         ["<< /Type /Font /Subtype /CIDFontType0 /BaseFont /Mincho\n"
          "/CIDSystemInfo << /Registry (Adobe) /Ordering (Japan1) /Supplement 2 >> >>"])

    # Glyphs of a tenth of the font size: without the font matrix, every gap would
    # look like a space or none would
    page(output / "type3.pdf",
         "BT /F1 1 Tf 12 0 0 12 20 150 Tm [(ab) -40 (ba) -400 (a)] TJ ET",
         "/F1 << /Type /Font /Subtype /Type3 /FontBBox [0 0 100 100] /FontMatrix [0.01 0 0 0.01 0 0]\n"
         "/CharProcs << /a 5 0 R /b 5 0 R >> /Encoding << /Differences [97 /a /b] >>\n"
         "/FirstChar 97 /LastChar 98 /Widths [50 50] /Resources << >> >>",
         [stream("50 0 0 0 50 50 d1 0 0 40 40 re f")])

    # The encoding exists only in the font program, as in many LaTeX documents
    program = ("%!PS-AdobeFont-1.0: Custom\n/Encoding 256 array\n0 1 255 {1 index exch /.notdef put} for\n"
               "dup 12 /fi put\ndup 97 /a put\nreadonly def\ncurrentfile eexec\n")
    page(output / "built_in_encoding.pdf",
         "BT /F1 12 Tf 20 150 Td <0C61> Tj ET",
         "/F1 << /Type /Font /Subtype /Type1 /BaseFont /ABCDEF+Custom /FirstChar 12 /LastChar 12 /Widths [556]\n"
         "/FontDescriptor << /Type /FontDescriptor /FontName /ABCDEF+Custom /Flags 4 /FontFile 5 0 R >> >>",
         [stream(program, f"/Length1 {len(program)} /Length2 0 /Length3 0")])

    form = "/Type /XObject /Subtype /Form /BBox [0 0 300 200]"
    page(output / "forms.pdf",
         "BT /F1 12 Tf 20 150 Td (page) Tj ET /Outer Do BT /F1 12 Tf 20 50 Td (after) Tj ET",
         f"/F1 {HELVETICA}",
         [stream("BT /F9 12 Tf 20 100 Td (outer) Tj ET q /Inner Do", form
                 + f" /Resources << /Font << /F9 {HELVETICA} >> /XObject << /Inner 6 0 R >> >>"),
          # Without resources, and drawing the form that draws it
          stream("Q Q BT /F9 12 Tf 0 0 Td (inner) Tj ET /Inner Do", form + " /Matrix [1 0 0 1 20 80]")],
         resources="/XObject << /Outer 5 0 R >>")

    page(output / "rotated.pdf",
         "BT /F1 12 Tf 0 1 -1 0 40 20 Tm (upright when turned) Tj 0 1 -1 0 60 20 Tm (second) Tj ET",
         f"/F1 {HELVETICA}", attributes="/Rotate 90")

    page(output / "drawing_modes.pdf",
         # Invisible text, fake bold, an inline image and an unbalanced Q
         "Q BT /F1 12 Tf 3 Tr 20 150 Td (invisible) Tj ET\n"
         "BT 0 Tr /F1 12 Tf 20 130 Td (bold) Tj 0.3 0 Td (bold) Tj ET\n"
         "q 10 0 0 10 0 0 cm BI /W 2 /H 2 /BPC 8 /CS /G ID abcd EI Q\n"
         "BT /F1 12 Tf 20 110 Td (after image) Tj ET\n"
         "BT /F1 12 Tf 20 900 Td (off the page) Tj ET",
         f"/F1 {HELVETICA}")

    page(output / "columns.pdf",
         "BT /F1 10 Tf 20 150 Td (Item) Tj 0 -14 Td (Tea) Tj 0 -14 Td (Coffee) Tj\n"
         "150 28 Td (Price) Tj 0 -14 Td (3.50) Tj 0 -14 Td (4.20) Tj ET",
         f"/F1 {HELVETICA}")

    # Attributes from the page tree, a token split between streams, and a broken page
    write_pdf(output / "pages.pdf", [
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R 4 0 R 5 0 R] /Count 3 /MediaBox [0 0 300 200]\n"
        f"/Resources << /Font << /F1 {HELVETICA} >> >> >>",
        "<< /Type /Page /Parent 2 0 R /Contents [6 0 R 7 0 R] >>",
        "<< /Type /Page /Parent 2 0 R /Contents 8 0 R >>",
        "<< /Type /Page /Parent 2 0 R >>",
        stream("BT /F1 12 Tf 20 150 Td (first) Tj 0 -14 Td"),
        stream("(page) Tj ET"),
        stream("BT /F1 12 Tf 20 150 Td (broken) Tj /F1 Tf ET"),
    ])

    # Twenty forms that each draw the next one ten times
    bomb = [stream("/Next Do " * 10, form + f" /Resources << /XObject << /Next {number} 0 R >> >>")
            for number in range(6, 25)]
    page(output / "form_bomb.pdf",
         "BT /F1 12 Tf 20 150 Td (before) Tj ET /Bomb Do BT /F1 12 Tf 20 100 Td (after) Tj ET",
         f"/F1 {HELVETICA}", [*bomb, stream("", form)], resources="/XObject << /Bomb 5 0 R >>")

    # The same with a last form that cannot be read
    unreadable = b"<< /Length 4 /Filter /FlateDecode " + form.encode() + b" >>\nstream\nnone\nendstream"
    page(output / "broken_form_bomb.pdf", "BT /F1 12 Tf 20 150 Td (before) Tj ET /Bomb Do", f"/F1 {HELVETICA}",
         [*bomb, unreadable], resources="/XObject << /Bomb 5 0 R >>")

    # And with a last form that is not even an object. Looking it up takes long, so there
    # are only four levels.
    page(output / "damaged_form.pdf", "BT /F1 12 Tf 20 150 Td (before) Tj ET /Bomb Do", f"/F1 {HELVETICA}",
         [*bomb[:3], "<< /Length 0 /BBox [0 0 >>"], resources="/XObject << /Bomb 5 0 R >>")

    # A character that stands for more text than any real one
    page(output / "long_character.pdf",
         "BT /F1 12 Tf 20 150 Td (ab) Tj ET",
         "/F1 << /Type /Font /Subtype /TrueType /BaseFont /ABCDEF+Custom /FirstChar 97 /LastChar 98\n"
         "/Widths [500 500] /ToUnicode 5 0 R >>",
         [stream(cmap("2 beginbfchar\n<61> <" + "0058" * 1000 + ">\n<62> <0059>\nendbfchar", "<00> <FF>"))])

    # The same long list of widths over and over
    page(output / "repeated_widths.pdf",
         "BT /F1 12 Tf 20 150 Td <0041> Tj ET",
         "/F1 << /Type /Font /Subtype /Type0 /BaseFont /Custom /Encoding /Identity-H /ToUnicode /Identity-H\n"
         "/DescendantFonts [5 0 R] >>",
         ["<< /Type /Font /Subtype /CIDFontType2 /BaseFont /Custom /W [" + "0 6 0 R " * 1100 + "] >>",
          "[" + "500 " * 1000 + "]"])

    # A title with a shadow, which is only printed once
    page(output / "shadow.pdf",
         "BT /F1 36 Tf 54.5 97 Td (Title) Tj -3 3 Td (Title) Tj ET", f"/F1 {HELVETICA}")

    # A page too large to round its size
    write_pdf(output / "huge_page.pdf", [
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 1{'0' * 307}.0 200] /Contents 4 0 R\n"
        f"/Resources << /Font << /F1 {HELVETICA} >> >> >>",
        stream("BT /F1 12 Tf 20 150 Td (text) Tj ET"),
    ])

    # Names that would clear the screen if they were printed as they are
    page(output / "control_characters.pdf",
         "BT /F1 12 Tf 20 150 Td (text) Tj ET /Form#1B#5B2J Do",
         "/F1 << /Type /Font /Subtype /TrueType /BaseFont /Font#1B#5B2J /FirstChar 97 /LastChar 98\n"
         "/Widths [500 500] >>",
         [unreadable], resources="/XObject << /Form#1B#5B2J 5 0 R >>")

    # Far fewer pages than the page tree claims
    write_pdf(output / "missing_pages.pdf", [
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R] /Count 9999999 >>",
        f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 300 200] /Contents 4 0 R\n"
        f"/Resources << /Font << /F1 {HELVETICA} >> >> >>",
        stream("BT /F1 12 Tf 20 150 Td (only page) Tj ET"),
    ])


if __name__ == "__main__":
    main()
