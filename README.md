# Blocksprout

Blocksprout (eski adıyla Underlands): oyun (C++20, SDL2) ve çevrimiçi sunucusu.

## Derleme

```bash
cmake -S cpp -B cpp/build -DCMAKE_PREFIX_PATH=/opt/homebrew && cmake --build cpp/build -j8 && ctest --test-dir cpp/build
```

## Yeni sürüm yayınlama

1. `tools/release.sh` çalıştır. Sürümü bir artırır, testleri koşar, `update/` klasörünü ve ilk kurulum için `dist/Blocksprout-mac.zip` dosyasını hazırlar.
2. `cpp/VERSION` ve `update/` klasörünü commit edip push et.
3. Sunucuyu yeniden kur (Portainer: pull and redeploy).

Açık oyunlar yeniden bağlanınca yeni sürümü indirir, SHA-256 ile doğrular ve kendini yeniler. Açılamayan sürüm bir daha denenmez, kurulu sürüme dönülür. Paket şimdilik yalnızca Apple silicon Mac için hazırlanır.

## Steam

`tools/release.sh` Steam için ayrı bir uygulama da hazırlar: `dist/steam/Blocksprout.app`. Bu sürümde video reklamı ve kendini güncelleme kapalıdır. Steam ödüllü reklama izin vermez, güncellemeyi de kendisi dağıtır.

## Ödüllü video (ayeT-Studios)

Ayarlar girilmeden mağazada video kartı görünmez.

1. ayeT-Studios'ta yayıncı hesabı aç, `Website` türünde bir placement ve `Rewarded Video` adslot ekle.
2. Placement'ın Callback URL'si:
   `https://underlands.octotech.az/ads/reward?tx={transaction_id}&uid={external_identifier}&amount={currency_amount}&slot={adslot_id}&usd={payout_usd}`
3. Adslot ayarlarında "Send S2S Callbacks" seçeneğini aç.
4. Portainer'da stack ortam değişkenleri: `AYET_KEY` (API anahtarı), `AYET_PLACEMENT` (numara), `AYET_ADSLOT` (ad), `AYET_ADSLOT_ID` (numara), `AD_GEMS` (video başına gem, varsayılan 100). Anahtarı depoya yazma.
5. Panelde verilen satırları sunucuda `/datastore/underlands/data/ads/ads.txt` dosyasına koy. `/ads.txt` adresinden yayınlanır.
6. İzin penceresi (CMP) kodunu `/datastore/underlands/data/ads/head.html` dosyasına koy. Bu olmadan AB'deki oyunculara reklam gelmeyebilir.

Gem yalnızca reklam ağının imzalı bildirimiyle verilir ve her işlem bir kez sayılır.
