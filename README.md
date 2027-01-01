# hajimu_engine_2d

**v1.2.1** | 1行・1列のタイルCSVを扱えるようにし、足場への接地判定を修正。

```sh
hajimu pkg add engine_2d
hajimu pkg audit
```


> **はじむ言語**向け 軽量 2D 物理エンジン + CSV タイルマップシステム

外部ライブラリ不要の AABB 物理エンジンと、CSV ファイルからタイルマップを読み込むシステムを提供します。  
`hajimu_engine_render` と組み合わせてプラットフォーマーゲームやタイルマップゲームを作れます。

---

## 特徴

- **外部ライブラリ不要** — 標準 C11 のみ (math.h)  
- **AABB 物理** — Static / Dynamic / Kinematic の 3 種ボディ、重力・反発・減衰  
- **接地判定** — `物体接地中()` で地面に立っているか確認  
- **CSV タイルマップ** — `tile_index > 0` のセルを自動でソリッド判定  
- **ボディ ↔ マップ衝突解決** — `タイルマップ衝突解決()` 1 関数で完結  

---

## 依存

| 要件 | 詳細 |
|---|---|
| はじむ (nihongo) | v0.9 以上 |
| C11 コンパイラ | clang / gcc |
| CMake | 3.15 以上 |

---

## インストール

### 推奨: はじむパッケージマネージャー

```bash
hajimu パッケージ 追加 ReoShiozawa/hajimu_engine_2d
```

### ソースからビルド

```bash
git clone https://github.com/ReoShiozawa/hajimu_engine_2d.git
cd hajimu_engine_2d

make          # → build/engine_2d.hjp
make install  # → ~/.hajimu/plugins/engine_2d/
```

---

## クイックスタート

```jp
取込「engine_2d」

# 物理ワールド作成 (重力: x=0, y=500 px/s²)
変数「ワールド」 = 物理ワールド作成(0, 500)

# 地面 (Static)
変数「地面」 = 物体作成(「ワールド」, 0, 50, 300, 800, 20)

# プレイヤー (Dynamic)
変数「自機」 = 物体作成(「ワールド」, 1, 100, 100, 32, 48)

ループ開始
    変数「dt」 = デルタ時間()
    物理更新(「ワールド」, 「dt」)

    # 表示
    スプライト描画(プレイヤーTexID, 物体X(「ワールド」, 「自機」), 物体Y(「ワールド」, 「自機」), 32, 48)
ループ終わり
```

---

## API リファレンス

### 物理ワールド

| 関数 | 引数 | 戻り値 | 説明 |
|---|---|---|---|
| `物理ワールド作成(重力X, 重力Y)` | float, float | int (ワールドID) | ワールド生成 |
| `物理ワールド削除(id)` | int | null | ワールド解放 |
| `物理更新(id, dt)` | int, float | null | 毎フレーム呼ぶ |

### ボディ (物体)

| 関数 | 引数 | 戻り値 | 説明 |
|---|---|---|---|
| `物体作成(world, type, x, y, w, h)` | — | int (BodyID) | type: 0=static 1=dynamic 2=kinematic |
| `物体削除(world, body)` | — | null | ボディ解放 |
| `物体X(world, body)` | — | float | 左上 X |
| `物体Y(world, body)` | — | float | 左上 Y |
| `物体幅(world, body)` | — | float | 幅 |
| `物体高さ(world, body)` | — | float | 高さ |
| `物体位置設定(world, body, x, y)` | — | null | テレポート |
| `物体速度X(world, body)` | — | float | X 方向速度 |
| `物体速度Y(world, body)` | — | float | Y 方向速度 |
| `物体速度設定(world, body, vx, vy)` | — | null | 速度変更 |
| `物体速度加算(world, body, dvx, dvy)` | — | null | 速度加算 |
| `重力スケール設定(world, body, s)` | — | null | 1.0=標準, 0=無重力 |
| `反発設定(world, body, r)` | — | null | 0=吸収 〜 1=完全弾性 |
| `減衰設定(world, body, d)` | — | null | 0=なし 〜 1=即停止 |
| `物体重複確認(world, a, b)` | — | bool | 2 ボディが接触中か |
| `物体矩形重複(world, body, x,y,w,h)` | — | bool | ボディと矩形が接触中か |
| `物体接地中(world, body)` | — | bool | 地面に立っているか |

### タイルマップ

| 関数 | 引数 | 戻り値 | 説明 |
|---|---|---|---|
| `タイルマップCSV読込(path, tileW, tileH)` | str, int, int | int (MapID) | CSV ファイルから読込 |
| `タイルマップ削除(map)` | int | null | 解放 |
| `タイル列数(map)` | int | int | — |
| `タイル行数(map)` | int | int | — |
| `マップ幅(map)` | int | float | px |
| `マップ高さ(map)` | int | float | px |
| `タイル幅(map)` | int | int | px |
| `タイル高さ(map)` | int | int | px |
| `タイル取得(map, col, row)` | — | int | タイルインデックス |
| `タイル設定(map, col, row, idx)` | — | null | タイル書き換え |
| `タイルマップ衝突解決(map, world, body)` | — | null | ボディ押し出し |
| `マップ矩形重複(map, x, y, w, h)` | — | bool | センサー判定 |

### CSV フォーマット

```csv
0,0,0,0,0
0,0,1,0,0
1,1,1,1,1
```

- `0` = 空気 (通り抜け可)  
- `1` 以上 = ソリッドタイル  
- 任意のインデックスでスプライトシート描画が可能

---

## サンプル

- [examples/hello_2d.jp](examples/hello_2d.jp) — 物理ボールとタイルマップ

---

## ライセンス

MIT License — Copyright (c) 2026 Reo Shiozawa

## 図面・スケッチの表示座標

既存の物理ワールド／タイルマップとは独立した、状態を持たない倍精度の座標変換。入力のview配列は [world基準x,y,画面基準x,y,倍率px/単位,回転角（度）,Y上向き(0/1)]。worldの基準を先に引き、UIの論理pixel座標へ変換する。Y上向き=1なら画面のY軸を反転。画面ピクセル密度やDPI変換はホストで扱う。

~~~hajimu
取り込む "./engine_2d.hjp" として S
変数 view = [1000000000,1000000000,24,20,16,0,1]
変数 点列 = [1000000000,1000000000,1000000003,1000000000]
変数 px = S["スケッチ点列変換"](view,点列,偽)
変数 寸法線 = S["スケッチ寸法表示線"]([px[0],px[1]],[px[2],px[3]],12,5)
変数 保存視点 = view
view = S["スケッチ基準ズーム"](view,[40,20],1.5)
// ドラッグをキャンセルする場合: view = 保存視点
~~~

| 操作 | 引数・結果 |
|---|---|
| スケッチ点列変換 | (view,平坦なxy列,逆変換か) → f64 平坦なxy列 |
| スケッチ平行移動 | (view,dx,dy) → 新しいview、元は保持 |
| スケッチ基準ズーム | (view,画面基準点xy,倍率) → 新しいview。画面基準点のworld位置が保たれる |
| スケッチ寸法表示線 | (画面点A,画面点B,符号付きoffset px,矢印長px) → 7本の線xyxyとラベル中心xy、計30個のf64 |
| スケッチ十字補助線 | (画面幅,画面高さ,基準点x,y) → 2本の線xyxy（8個） |

寸法表示線は2本の補助線、中央の寸法線、4本の矢印線を順に返す。短い寸法線では矢印を外側へ向ける。文字列や数値ラベルの生成は行わない。**表示座標や逆変換の結果を精密測定値・幾何の正本としないこと。** 寸法表記は文書側で確定した測定値を使用する。UIのfocus、キャンセル、保存視点、CAD拘束解法は呼出側の責任。

全点の検証後のみ結果を返す。点数上限262,144、world成分±10¹⁵、画面成分±10¹²、倍率10⁻⁹〜10⁹、回転±360度。nonfinite・不正形状・範囲外は無。C APIは `eng_sketch.h` を参照。既存の物理・タイル描画、配布済みbin/distは変更しない。

実機回帰：`python3 tests/sketch_api.py /path/to/nihongo /path/to/engine_2d.hjp`。任意の第3パスにビルド済み `engine_render.hjp` を渡すと、独立配置した線と実GPU RGBAを全画素比較する。
