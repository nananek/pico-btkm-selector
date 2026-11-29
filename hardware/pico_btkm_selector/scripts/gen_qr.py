#!/usr/bin/env python3
"""Generate the repository QR matrix used by gen_pcb.py."""

from pathlib import Path
import json
import sys

import cv2
import numpy as np
import qrcode

URL = "https://github.com/nananek/pico-btkm-selector"
ROOT = Path(__file__).resolve().parent.parent
OUT_JSON = ROOT / "qr_repo.json"
OUT_PREVIEW = ROOT / "qr-preview.png"
OUT_BACK = ROOT / "qr-preview-back.png"


def write_png(path, matrix):
    image = np.where(matrix, 0, 255).astype(np.uint8)
    image = cv2.resize(image, None, fx=10, fy=10, interpolation=cv2.INTER_NEAREST)
    cv2.imwrite(str(path), image)


def main() -> int:
    qr = qrcode.QRCode(
        version=None,
        error_correction=qrcode.constants.ERROR_CORRECT_L,
        box_size=1,
        border=4,
    )
    qr.add_data(URL)
    qr.make(fit=True)
    matrix = [[1 if value else 0 for value in row] for row in qr.get_matrix()]
    rows = ["".join(str(value) for value in row) for row in matrix]

    OUT_JSON.write_text(
        json.dumps(
            {
                "url": URL,
                "rows": rows,
                "module_mm": 0.35,
                "origin_mm": [62.5, 1.5],
            },
            ensure_ascii=False,
            indent=2,
        ) + "\n",
        encoding="utf-8",
    )

    array = np.array(matrix, dtype=np.uint8)
    write_png(OUT_PREVIEW, array)
    write_png(OUT_BACK, array[:, ::-1])

    detector = cv2.QRCodeDetector()
    normal, _, _ = detector.detectAndDecode(
        cv2.resize(np.where(array, 0, 255).astype(np.uint8), None,
                   fx=10, fy=10, interpolation=cv2.INTER_NEAREST)
    )
    back, _, _ = detector.detectAndDecode(
        cv2.resize(np.where(array[:, ::-1], 0, 255).astype(np.uint8), None,
                   fx=10, fy=10, interpolation=cv2.INTER_NEAREST)
    )
    print(f"matrix {len(rows)} x {len(rows[0])}")
    print(f"normal preview decodes: {normal!r}")
    print(f"mirrored preview decodes: {back!r}")
    if normal != URL:
        print("normal preview did not decode to the URL", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
