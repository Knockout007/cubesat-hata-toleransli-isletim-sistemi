"""Kartta yapılan deneylerin sonucunu, meta veri başlığıyla birlikte CSV olarak yazar (DEGERLENDIRME §5)."""

import csv
import subprocess
from dataclasses import asdict, dataclass, fields
from datetime import datetime
from pathlib import Path


@dataclass(frozen=True)
class DeneyKimligi:
    kod: str
    aciklama: str
    seed: int
    yapilandirma: dict[str, object]


def commit_kimligi(proje_koku: Path) -> str:
    """Kısa commit kimliği. Commit edilmemiş kaynak değişikliği varsa sonuna '-dirty' eklenir."""

    def git(*parametreler: str) -> str:
        komut = ["git", "-C", str(proje_koku), *parametreler]
        return subprocess.run(komut, capture_output=True, text=True, check=True).stdout.strip()

    # Ölçümü etkilemeyenler sayılmaz: yeni bir ölçüm veya editör ayarı, kodu commit edilmemiş göstermemeli.
    degisiklik = git("status", "--porcelain", "--", ".", ":(exclude)olcumler", ":(exclude).vscode")
    return git("rev-parse", "--short", "HEAD") + ("-dirty" if degisiklik else "")


def kaydet(hedef: Path, kimlik: DeneyKimligi, commit: str, satirlar: list) -> None:
    """`satirlar` aynı dataclass'ın nesneleridir; sütun adları alan adlarından gelir."""
    yapilandirma = "; ".join(f"{ad}={deger}" for ad, deger in kimlik.yapilandirma.items())
    with hedef.open("w", encoding="utf-8", newline="\n") as dosya:
        dosya.write(f"# deney: {kimlik.kod}\n# aciklama: {kimlik.aciklama}\n")
        dosya.write(f"# tarih: {datetime.now().isoformat(timespec='seconds')}\n")
        dosya.write(f"# commit: {commit}\n# seed: {kimlik.seed}\n# yapilandirma: {yapilandirma}\n")
        yazici = csv.DictWriter(dosya, [alan.name for alan in fields(satirlar[0])], lineterminator="\n")
        yazici.writeheader()
        for satir in satirlar:
            degerler = asdict(satir)
            yazici.writerow({ad: int(d) if isinstance(d, bool) else d for ad, d in degerler.items()})
