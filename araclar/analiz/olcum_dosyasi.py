"""Deney CSV'lerini meta veri başlığıyla birlikte okuyan sınıf.

Dosyanın başındaki '#' satırları deneyin kimliğidir (commit, seed, yapılandırma). Grafikler sabitleri
(ör. bellek boyutu) buradan alır; elle yazılsaydı deney ayarı değişince grafik sessizce yanlış kalırdı.
"""

import csv
from pathlib import Path


class OlcumDosyasi:
    """Bir deneyin meta verisi ve satırları."""

    def __init__(self, yol: Path):
        self.yol = Path(yol)
        self.meta: dict[str, str] = {}
        self.satirlar: list[dict[str, str]] = []
        self._oku()

    def _oku(self) -> None:
        veri_satirlari = []
        with self.yol.open(encoding="utf-8", newline="") as dosya:
            for satir in dosya:
                if satir.startswith("#"):
                    ad, _, deger = satir[1:].partition(":")
                    self.meta[ad.strip()] = deger.strip()
                elif satir.strip():
                    veri_satirlari.append(satir)
        self.satirlar = list(csv.DictReader(veri_satirlari))
        if not self.satirlar:
            raise ValueError(f"{self.yol} dosyasında veri satırı yok.")

    @property
    def yapilandirma(self) -> dict[str, str]:
        """'ad=deger; ad=deger' biçimindeki yapılandırma satırı."""
        parcalar = self.meta["yapilandirma"].split(";")
        return dict(parca.strip().split("=", 1) for parca in parcalar)

    @property
    def tekrar_uretilebilir(self) -> bool:
        """Ölçüm, git'te karşılığı olan bir kodla mı alınmış?"""
        commit = self.meta.get("commit", "bilinmiyor")
        return commit != "bilinmiyor" and not commit.endswith("-dirty")

    def kimlik(self) -> str:
        return f"{self.yol.name}, commit {self.meta.get('commit')}, seed {self.meta.get('seed')}"
