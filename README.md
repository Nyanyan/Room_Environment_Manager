# Room_Environment_Manager

ESP32-based environment manager with Slack



## About

This project can do

* measure temperature, humidity, atmospheric pressure, and CO2 concentration
* show room environment on display
* send room environment on Slack every 1 hour
* send room environment graph (bitmap image) on Slack
* control an air conditioner via Slack
* control an optional humidifier via Slack, including humidity PID control and refill alerts

Graphs:

![graph](image/graph.png)

## Hardware

You need

* Main Module:
  * [ESP32 Dev Module (4MB)](https://akizukidenshi.com/catalog/g/g115673/)
  * [BME680](https://akizukidenshi.com/catalog/g/g114469/)
    * Temperature & Humidity & Atmospheric Pressure Sensor
    * I2C
  * [MH-Z19C](https://akizukidenshi.com/catalog/g/g116142/)
    * CO2 Sensor
    * Serial (RX=16, TX=17)
  * [SC2004CSLB](https://akizukidenshi.com/catalog/g/g100036/)
    * LCD Character Module (20x4)
* Air Conditioner Control Module:
  * [XIAO ESP32C3](https://akizukidenshi.com/catalog/g/g117454/)
  * Infrared LED
  * 2SC1815 Transistor
  * Some Resistors
* Additional Sensor Module 1:
  * [XIAO ESP32C3](https://akizukidenshi.com/catalog/g/g117454/)
  * [SHT40I](https://akizukidenshi.com/catalog/g/g130207/)
    * Temperature & Humidity Sensor
    * I2C
* Additional Sensor Module 2:
  * [XIAO ESP32C3](https://akizukidenshi.com/catalog/g/g117454/)
  * [BME280](https://akizukidenshi.com/catalog/g/g109421/)
    * Temperature & Humidity & Atmospheric Pressure Sensor
    * I2C
* Additional Sensor Module 3:
  * [XIAO ESP32C3](https://akizukidenshi.com/catalog/g/g117454/)
  * [SHT31](https://akizukidenshi.com/catalog/g/g112125/)
    * Temperature & Humidity Sensor
    * I2C

* Air Conditioner
  * I used Panasonic's one



## Hardware (Lite version)

* [XIAO ESP32C3](https://akizukidenshi.com/catalog/g/g117454/)
* [BME280](https://akizukidenshi.com/catalog/g/g109421/)
  * Temperature & Humidity & Atmospheric Pressure Sensor
  * I2C
* [SC2004CSLB](https://akizukidenshi.com/catalog/g/g100036/)
  * LCD Character Module (20x4)
* Infrared LED
* 2SC1815 Transistor
* Some Resistors
  * LED current limiting resistor (~100R)
  * LCD contrast adjustment resistor (~3.3k)
  * Transistor related circuits (~1k & 10k)



## メイン機のWi-Fi設定

`main/room_environment_manager/token.h` に接続先を優先順に2組まで設定できます。

```cpp
#define WIFI_SSID   "first-ssid"
#define WIFI_PASS   "first-password"
#define WIFI_SSID_2 "second-ssid"
#define WIFI_PASS_2 "second-password"
```

起動時とWi-Fiの再初期化時に、1組目から順に各10秒まで接続を試します。接続できた時点でその接続先を使い、両方とも失敗した場合は1組目から繰り返します。1組だけ使う場合は、`WIFI_SSID_2` を空文字列 `""` にするか、2組目の定義を省略してください。

## Slack

You need

* Slack bot token
  * channels:history for public channel message events
  * groups:history for private channel message events
  * chat:write
  * files:write
* Slack app-level token for Socket Mode
  * create an app-level token with `connections:write`
  * define it in `main/room_environment_manager/token.h` as `SLACK_APP_TOKEN`
* Socket Mode
  * enable Socket Mode in Slack app settings
  * no public Request URL is required when Socket Mode is enabled
* Event Subscriptions
  * enable events in Slack app settings
  * subscribe Bot Events to `message.channels` for public channels
  * subscribe Bot Events to `message.groups` for private channels
  * reinstall the Slack app after changing scopes/events
  * invite the bot to the target channel

## メインのLCD表示

20文字×4行のLCDは左列に気温・湿度・気圧・CO2、右列に時刻・エアコン状態・エアコンモード・加湿器モードを表示します。気圧とCO2は整数、気温・湿度・自動目標値は小数1桁です。

```text
23.5 *C   12:34:56
50.0 %    AC COOL 24
1013 hPa  AUTO C26.5
418 ppm   HM A55.0%
```

`AUTO C/D/H` は冷房・除湿・暖房の自動目標温度、`HM A` は加湿器の自動目標湿度です。手動時は `AC MANUAL` / `HM MANUAL` と表示します。各欄を空白で埋めてから固定幅で配置し、欠測・非数・表示幅を超える値は `--` に置き換えるため、前の文字や隣の欄へのはみ出しを防ぎます。

通常画面の時計は専用の表示タスクが現在時刻を1秒周期で読み出すため、センサー取得やSlack画像送信などでメイン処理が待機していても更新します。LCDへの書き込みはこのタスクに集約し、変化した文字だけを書き換えます。時刻未取得時は `--:--:--` と表示します。

`python tests/display/run_tests.py` で表示内容、桁数やモード変更後の消し残し、欠測・範囲外入力、メイン処理が停止している間の毎秒更新と日付またぎを検証できます。

## 環境レポート（main版）

`monitor` と毎時の定期報告は、Slack公式の [Block Kit tableブロック](https://docs.slack.dev/reference/block-kit/blocks/table-block/) で環境データを表示します。行は `親`、`子1`・`子2`・…、`代表`、列はセンサー名・温度（°C）・湿度（%）・気圧（hPa）・CO2（ppm）です。数値は右揃えで、温度・湿度・気圧は小数1桁、CO2は整数、欠測値は `N/A` と表示します。加湿器の目標湿度を含め、湿度の表示単位は `%` です。

同じメッセージ内に高温アラート、エアコン・加湿器の状態、通知設定、`Connection` 欄、グラフのリンクも表示します。通知・読み上げ用のトップレベル `text` にも全センサーの値と状態を含めます。

気温グラフにはエアコンの自動目標温度（紫の破線）と設定温度の帯、湿度グラフには加湿器の自動目標湿度（紫の破線）を表示します。エアコンの設定温度は、暖房なら薄い赤、冷房・除湿なら薄い青の、途切れない幅5ピクセルの帯で表示し、温度変更は段差でつなぎます。帯は50%透過とし、重なった測定線・目標線・目盛り・昼夜の背景色と帯の色をRGB各成分で半分ずつ混ぜます。

目標線と帯は直近24時間の設定履歴で、測定値の黒線と同じ時刻に対応します。目標線はその時点でオートモードだった区間だけ、設定温度の帯は運転していた区間だけ表示します。解除・停止・欠測の区間はつながず、暖房と冷房・除湿の切り替わりでは帯の色を切り替えます。縦軸は測定値と設定履歴を含む範囲に調整します。

湿度グラフの上枠は、加湿器の強運転を緑、弱運転を赤で示します。同じ10分枠で両方を使った場合は、子機の応答で確認した運転時間の比率で緑と赤を混ぜます。停止中と運転状態が不明な時間は集計から外し、運転の記録がない枠は灰色で表示します。手動運転と自動運転の両方を記録します。

履歴は測定値と同じ10分枠に対応します。目標線とエアコンの帯は枠内の最後の設定を表示し、加湿器の上枠は枠内の強・弱それぞれの運転時間を集計します。履歴はRAM上に保存するため再起動で消えます。

`python tests/graph/run_tests.py` で、設定や運転モードの履歴、日付またぎ、気温グラフの帯、湿度グラフの上枠と時間比による色の混合、JPEGエンコーダーへ渡す色、湿度0%・100%や欠測時の描画を検証できます。`--preview-dir /path/to/output` を付けると、設定や運転モードが途中で変わる気温・湿度グラフの描画例をPPM画像で出力します。

## Slack受信処理（main版）

Socket Modeのイベントは、WebSocketのペイロードを256バイトずつ読み、ArduinoJsonのフィルターで必要な項目だけ解析します。添付、プレビュー、更新前メッセージなどを受信サイズ分の `String` に保存することはありません。8KiBを超える通常のイベントにも対応し、分割フレームと途中のPing/Pongを処理します。

受信確認（ACK）は、Bot投稿・メッセージ更新・対象外チャンネルなどを除外する前に送信します。Bot識別情報があるメッセージは、`subtype` がなくてもコマンドとして実行しません。受け付けるコマンド本文は512バイトまでです。

処理量の上限は、1メッセージのペイロード合計256KiB、制御フレームを含め128フレーム、受信時間2.5秒（進捗がない場合は1秒）です。フィルターと解析結果のヒープ確保には合計16KiBの上限があります。保持対象の本文などが大きすぎて解析できないイベントは実行せず、残りを読み捨てます。その時点で `envelope_id` を取得できていればACKします。取得できなかった場合はACKできない旨をログに出します。通信断・不正なフレーム・受信上限超過の場合は接続を閉じて再接続します。

診断ログにはフレーム長、opcode、FIN、メッセージ全体の長さ、JSON解析のピーク確保量、イベント種別・subtype・再送回数を表示します。JSON解析用の確保量には、TLSなど別の処理が使うメモリは含みません。

Python 3、C++17対応の `g++` とArduinoJson 7を使い、以下で受信処理のテストを実行できます。

```sh
python tests/slack/run_tests.py --arduinojson-dir /path/to/ArduinoJson
```

ライブラリのパスは `ARDUINOJSON_DIR` 環境変数でも指定できます。テストは実際の受信・ACK・コマンド振り分けコードを使用し、18万バイトのイベント、分割フレーム、Bot投稿、次のフレームの保持、タイムアウト、不正フレーム、メモリ上限を確認します。環境レポートについても、実際の送信コードを使い、tableブロックのJSON構造、値・単位・欠測値、通知用テキスト、従来のテキスト通知との互換性を検証します。実際のSlack接続や秘密情報を含む `token.h` は使用しません。

## 一括停止とお気に入り（main版）

| Slackコマンド | 動作 |
| --- | --- |
| `all off` | エアコン・加湿器を両方停止し、両方の自動制御も解除 |
| `pr n ac h 22` | エアコンのお気に入りを「暖房22°C」で登録・上書き |
| `pr n ac a c 26.5` | エアコンのお気に入りを「冷房の自動目標26.5°C」で登録・上書き |
| `pr n hm a 53` | 加湿器のお気に入りを「目標湿度53%の自動制御」で登録・上書き |
| `pr on` | 登録済みのお気に入りをエアコン、加湿器の順に実行 |
| `pr show` | 両機器のお気に入りを表示。未登録の機器は `(empty)` |
| `pr clear` / `pr c` | 両機器のお気に入りを全消去 |

お気に入りは機器ごとに1件です。`pr n` は指定した機器の登録だけを上書きし、もう片方は保持します。登録・消去の時点では運転状態を変えません。片方だけ登録している場合、`pr on` は登録済みの機器だけを操作します。`all off` で停止してもお気に入りは保持します。

`pr n` の後ろには、エアコンの `ac c/d/h [温度]`、`ac a c/d/h [温度]`、`ac off`、`ac a off`、加湿器の `hm on w/s`、`hm off`、`hm a [湿度]` を指定できます。既存の長い綴り（`heat`、`auto`、`strong` など）も使えます。加湿器の自動制御には `a` または `auto` が必要です。エアコンの温度は16〜30°Cで、手動設定は整数、自動目標は小数も使えます。湿度は0〜100%で小数も使えます。不正な入力では登録内容を変更しません。

お気に入りはEEPROMに保存するため再起動後も残ります。既存の設定・予約の保存位置は変更していません。`reserve` による `pr on` と `all off` の予約にも対応します。予約した `pr on` は、実行時点のお気に入りを使います。

`python tests/commands/run_tests.py` で、実際のコマンド処理・加湿器制御・EEPROM保存コードを使い、一括停止、機器別の登録・上書き・実行・全消去、未登録・未接続時の動作、不正入力、保存失敗、既存設定・予約との互換性を検証できます。ネットワーク・エアコン送信・EEPROMは模擬処理を使い、秘密情報を含む `token.h` は使用しません。

## 加湿器（main版・任意設置）

配線とESP-NOWのMACアドレス設定は [加湿器子機の説明](main/humidifier/README.md) を参照してください。既存のArduino ESP32 core 2.0.17で動作する構成です。

| Slackコマンド | 動作 |
| --- | --- |
| `hm on w` / `hm on weak` | 弱運転。自動制御を解除 |
| `hm on s` / `hm on strong` | 強運転。自動制御を解除 |
| `hm off` | 停止。自動制御も解除（未接続時も解除） |
| `hm a 50` / `hm auto 50` | 目標50%RHでPID制御。目標は0〜100、小数も可 |
| `hm alert on` / `hm alert off` | 給水アラートの有効・無効 |
| `hm mention on` / `hm mention off` | 給水アラートの `@channel` メンションの有効・無効 |

給水アラートは既定で有効、メンションは無効、自動加湿は無効です。自動加湿の有効・無効、目標湿度、アラート・メンション設定をEEPROMに保存します。手動のON状態は再起動後に再送しません。既存のエアコン設定と予約領域の位置は変更していません。`reserve` でも同じ `hm` コマンドを使用できます。

`monitor` と毎時の定期レポートの `Humidifier` 欄に、加湿器の **OFF / WEAK / STRONG**、水切れの **YES / NO**、自動制御の目標湿度、通知設定を表示します。接続状態は `Connection` 欄の `Humidifier controller` に表示します。未接続時の運転状態と水切れは **UNKNOWN** です。給水アラートは水切れを確認したときに一度送信し、水切れが解消して再発するまで繰り返しません。通知を再度有効にしたときは継続中の水切れも通知します。

### 応答の遅い加湿器のPID制御

既存の代表湿度を入力とし、30秒以上の間隔でPIDを更新します。計算結果0〜100%を停止・弱・強に変換します。湿度の変化率を使うD項には120秒の一次フィルターをかけ、湿度が上昇中なら出力を抑えます。I項には飽和時の蓄積防止と0〜100%の制限を入れています。

| 切替 | PID出力 |
| --- | --- |
| 停止 → 弱 | 25%以上 |
| 弱 → 停止 | 10%未満 |
| 停止・弱 → 強 | 70%以上 |
| 強 → 弱 | 55%未満（10%未満なら停止） |

自動切替は最短2分間隔です。`hm a` で目標を指定し直した場合はPIDの履歴をリセットして直ちに再評価し、手動ON/OFFもこの間隔に制限されません。目標0は停止出力です。有効な湿度が得られない場合や給水が必要な場合はPIDをリセットし、停止を要求します（通信失敗時の再試行にも2分間隔を適用）。

係数は [humidifier_pid.h](main/room_environment_manager/humidifier_pid.h) にまとめています。現在の値は `Kp=30`、`Ki=0.07`、`Kd=45` です（誤差は湿度の百分率ポイント、時間は秒）。目標未満の湿度が続くと積分項が以前より早く出力を引き上げ、上昇中の湿度による出力低下も小さくなります。弱運転では目標に届かない2種類の室内モデルで、強に切り替わって目標に到達することを確認しています。実機での応答は未測定です。

### 未設置・通信断

親機に `HUMIDIFIER_MAC_ADDR` がなければ加湿器通信は完全に無効です。MACアドレスを設定していて子機が不在でも、既存の追加センサー問い合わせ（通常60秒間隔、1500ms待機）の通信枠を使うため、加湿器専用の待機時間は増えません。手動操作とPIDによる出力変更時は同じ通信処理を即時に実行します。未接続の定期警告は送信しません。

手動コマンドはLED状態を含む応答で成功を確認し、確認できなければその場で通知して終了します。後日の再接続時に手動コマンドを再送することはありません。自動加湿が有効なら、再接続して有効な湿度が得られると制御を再開します。子機は親機と5分間通信できない場合に運転停止を試みます。

### テスト

Python 3とC++17対応の `g++` があれば、`python tests/humidifier/run_tests.py` で実装コードを模擬ハードウェア上で検証できます。`CXX` 環境変数で別のC++コンパイラーを指定できます。秘密情報を含む実際の `token.h` は使用しません。
