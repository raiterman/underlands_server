# Bonk Worlds

Bonk Worlds (eski adlarıyla Underlands ve Blocksprout): oyun (C++20, SDL2) ve çevrimiçi sunucusu.

## Derleme

```bash
cmake -S cpp -B cpp/build -DCMAKE_PREFIX_PATH=/opt/homebrew && cmake --build cpp/build -j8 && ctest --test-dir cpp/build
```

Gökyüzü, logo ve ikon `python3 tools/make_art.py` ile, blok ve eşya resimleri `node src/items_cpp.js` ile üretilir.

## Yeni sürüm yayınlama

1. `tools/release.sh` çalıştır. Sürümü bir artırır, testleri koşar, `update/` klasörünü ve ilk kurulum için `dist/Bonk-Worlds-mac.zip` dosyasını hazırlar.
2. `cpp/VERSION` ve `update/` klasörünü commit edip push et.
3. Sunucuyu yeniden kur (Portainer: pull and redeploy).

Açık oyunlar yeniden bağlanınca yeni sürümü indirir, SHA-256 ile doğrular ve kendini yeniler. Açılamayan sürüm bir daha denenmez, kurulu sürüme dönülür. Paket şimdilik yalnızca Apple silicon Mac için hazırlanır.

## Steam

`tools/release.sh` Steam için ayrı bir uygulama da hazırlar: `dist/steam/Bonk Worlds.app`. Bu sürümde video reklamı ve kendini güncelleme kapalıdır. Steam ödüllü reklama izin vermez, güncellemeyi de kendisi dağıtır.

### Steam hesabı ve gem paketleri

Oyuncu Steam ile girer: adı Steam adıdır, eşyaları, seviyesi, XP'si ve gem'leri Steam hesabına kaydolur. Aynı bilgisayardaki misafir kaydı ilk girişte hesaba taşınır. Gem'i yalnızca sunucu, Steam ödemeyi onaylayınca verir.

1. Steamworks'te App ID al. SDK'daki `redistributable_bin/osx/libsteam_api.dylib` dosyasını bu depoda `steam/` klasörüne koy (git'e girmez), sonra `tools/release.sh` çalıştır.
2. Steamworks'te Microtransaction yetkisi olan bir publisher Web API anahtarı oluştur.
3. Sunucuda `STEAM_KEY` ve `STEAM_APPID` ortam değişkenlerini ayarla. Anahtarı depoya koyma.
4. Satın almalar önce Steam'in deneme ortamına gider, para çekilmez. Her şey çalışınca `STEAM_LIVE=1` yap.

Paketler ve dolar fiyatları `cpp/src/sim.hpp` içindeki `PACKS` tablosunda. İade edilen ödemelerin gem'i geri alınmaz.

## Yönetim paneli

Adres: `https://underlands.octotech.az/admin`, kullanıcı adı `alidev`. Oyuncuları, seviye, XP, gem ve eşyaları gösterip düzenler, gem ve paket yollar, moderatör atar. "Mağaza" sekmesi oyundaki mağazanın eşyalarını, paketlerini, fiyatlarını ve sırasını belirler. Moderatörler oyunda `/kick isim`, `/mute isim dakika`, `/unmute isim`, `/invis` (görünmezlik) ve `/noclip` (blokların içinden uçma) kullanır, kilitli dünyalarda ve bedrock dahil her bloğu kırar.

Depoda parolanın yalnızca tuzlanmış özeti var. Parolayı değiştirmek için `python3 tools/admin_password.py` çalıştır: yeni parola `admin-password.txt` dosyasına yazılır (git'e girmez), ekrana çıkan değeri sunucuda `ADMIN_HASH` olarak ayarla. `ADMIN_HASH=off` paneli kapatır.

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
