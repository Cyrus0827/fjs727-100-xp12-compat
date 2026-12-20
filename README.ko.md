# FlyJSim Boeing 727-100 V3.31 — X-Plane 12 호환 스크립트 및 성능 매뉴얼

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | **한국어**

> **X-Plane 12용 FlyJSim 727-100 V3.31 (`B721`) 비공식 커뮤니티 호환 스크립트, 비행 실측 성능 매뉴얼, 조종석 버그 카드 및 기술 격차 분석입니다.**  
> **비행 시뮬레이션 전용이며, FlyJSim 및 Laminar Research와 무관합니다.**  
> 본 저장소에는 저작권이 있는 `.acf`, `.afl`, `.obj`, 텍스처, 오디오 및 암호화된 SASL 모듈이 포함되지 않습니다.

---

## 구성

| 경로 | 설명 |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | SASL 오버라이드 환경에서의 수평안정판 트림 동기화 및 XP12 1100 로더 엔진 기본값 보정(고도별 `acf_throtmax_FWD`, 4점 JT8D-9 TSFC, 아이들 연료 유량). |
| `scripts/FJS721_XP12_AP.lua` | `FJS721/AP/*` 아래 바인딩 가능한 SP-50 오토파일럿 명령 11개. |
| `scripts/FJS721_XP12_Gauges.lua` | 저유량 구간(`< 1,350 lb/h`) 연료 유량계 바늘 표시 보정(표시 전용). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | 지상 시동 시 오일 압력 표시 보정(시험 버전). |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | 15페이지 A5 세로 순수 데이터 성능 매뉴얼(영어, 하단 빨간 문구 `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | 15페이지 A5 세로 순수 데이터 성능 매뉴얼(중국어). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | 인쇄용 3페이지 A5 조종석 기입 카드(이륙/상승, 순항, 착륙 — 영어). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | 인쇄용 3페이지 A5 조종석 기입 카드(중국어). |
| `docs/GAP_ANALYSIS_ZH.md` | 실제 727-100 / JT8D-9와의 차이 및 기술 분석(중국어). |
| `data/FJS727-100_XP12_Performance_Data.json` | Round 6 정상 상태 실측 데이터셋(저고도 `56`, 고고도 `290`, `Mmax` `23`, 정지 이륙 `72`, 상승 `63`). |
| `data/csv/*.csv` | CSV 형식 성능표 데이터. |

---

## 설치 방법

1. 정품 **FlyJSim 727 Series Pro V3.31**(`_FJS_727_Series_Pro_100_V3.31/727-100.acf`)과 **FlyWithLua**가 X-Plane 12에 설치되어 있는지 확인하세요.
2. `scripts/`의 Lua 스크립트 4개를 다음 경로로 복사하세요:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. 모든 스크립트는 `PLANE_ICAO == "B721"` 및 `_fjs_727_series_pro_100_v3.31` 디렉터리를 엄격히 검사하므로 다른 항공기에 영향을 주지 않습니다.

---

## 알려진 제한 사항

- **최대 정상 수평 비행 마하수**: 에어포일 `Mcrit = 0.900`에서도 SASL이 `acf_fuse_cd = 0.065`를 강제하므로 `Mmax = 0.877–0.878`(`FL290–FL310 @ 100k lb`)이 한계입니다.
- **고고도 SP-50 `ALT HOLD` 미세 진동**: 암호화된 SASL 내부 SP-50에서 약 `1.1 Hz` / `±0.030` 트림 한계주기가 발생합니다(`avgQ ≈ 0.17–0.20 °/s`, 엘리베이터 `= 0`). 외부 FlyWithLua 보정 패치는 위상 지연 및 와인드업으로 인해 채택하지 않고 `FJS721_XP12_Trim.lua` 원본을 유지했습니다.
- **15°C 초과 플랫레이팅 미지원**(XP12 `1100` ACF 제트 로더 한계).
- **시뮬레이션 참고 전용**(활주로 길이 기반 V1 계산, 비-ISA 순항 및 OEI 표 미포함).

---

## 라이선스

MIT License — 본 저장소의 원본 스크립트, 데이터, 문서 및 생성 PDF에만 적용됩니다.
