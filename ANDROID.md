# Google Play に出す手順

公開中のWebページを、そのままAndroidアプリとして包む方式（TWA）です。ゲームを直して `main` に入れると、アプリの中身も更新されます。

## 1. 開発者アカウントを作る
[Play Console](https://play.google.com/console/signup) で登録する（登録料と本人確認が必要）。

## 2. アプリのファイルを作る
1. [PWABuilder](https://www.pwabuilder.com/) に `https://hsriaf.github.io/kabuse-sanmoku/` を入れる
2. Package for stores → Android → Google Play を選ぶ
3. Package ID を決める（例 `io.github.hsriaf.haniwa`）。**公開後は変えられない**
4. App name は `はにわ戦争WEB版`、Signing key は `New`
5. ダウンロードしたZIPの `.aab` をPlayに出す

**`signing.keystore` と `signing-key-info.txt` は、なくさないよう安全な場所に保管する。このリポジトリには絶対に入れない**（公開リポジトリなので誰でも見られる）。

## 3. サイトとアプリをひもづける
これをしないと、アプリの上にアドレスバーが出る。

1. `hsriaf.github.io` という名前の公開リポジトリを作り、Pagesをオンにする
2. 空のファイル `.nojekyll` と、`.well-known/assetlinks.json` を入れる
3. `assetlinks.json` には、Play Console の「アプリの署名」に出るSHA-256と、アップロード鍵のSHA-256の両方を書く

```json
[{
  "relation": ["delegate_permission/common.handle_all_urls"],
  "target": {
    "namespace": "android_app",
    "package_name": "io.github.hsriaf.haniwa",
    "sha256_cert_fingerprints": ["Play側のSHA-256", "アップロード鍵のSHA-256"]
  }
}]
```

確認： https://hsriaf.github.io/.well-known/assetlinks.json が開けること。

## 4. ストアの情報を入れる
- アイコン：`icons/icon-512.png`
- フィーチャーグラフィック：`store/feature-1024x500.png`
- スクリーンショット：`store/phone-1.png`、`store/phone-2.png`
- プライバシーポリシー：`https://hsriaf.github.io/kabuse-sanmoku/privacy.html`
- 短い説明の例：大中小のはにわをかぶせて3つ並べる対戦ゲーム。Lv.99まであるCPUにオンライン対戦も。
- 広告なし、ログインなし。データの安全性の質問は、オンライン対戦で接続情報（IPアドレスなど）が外部サーバーと相手に送られることを踏まえて答える

## 5. テストして公開する
2023年11月13日より後に作った個人アカウントは、本番公開の前に「クローズドテスト」で12人以上が14日間続けて参加している必要がある。その後、本番公開を申請して審査を受ける。
