# HLM Group • Üretici ve tüketici senkronizasyonu

Teknik rapor ve tam deneylerin terminal çıktısı docs/REPORT.pdf dosyasındadır.

## Ubuntu / WSL ile çalıştırma

Makefile bulunan klasörde terminal aç. GCC, GNU Make, Bash ve awk kullanılır. Kaynak kod C11 ve POSIX Threads kullanır.

| Komut | Ne yapar? |
|---|---|
| `make` | Kaynakları derleyip proje dosyasını oluşturur. |
| `make hizli` | Önce derler, beş senaryonun üçer saniyelik kopyalarını çalıştırır. Ana ayar dosyaları değişmez. |
| `make deneyler` | Her deneyi tek başına 60 saniye çalıştırır. Toplam yaklaşık 5 dakika sürer. |
| `make test9` | İki kısa koşuda sıfır ve bir kilitlenme bekler. |
| `make deney3` | Yalnızca 60 saniyelik kilitlenme deneyini çalıştırır. |
| `make run` | src/config/ayar.txt ile beş saniyelik gösterimi başlatır. |
| `make run AYAR=src/config/ornek.txt` | Yönergedeki 20 saniyelik örneği çalıştırır. |
| `make clean` | Sadece derlenmiş proje dosyasını kaldırır. |

Her toplu koşuda logs altında yeni bir deney klasörü açılır. Terminal tam yolun proje klasörüne göre konumunu gösterir. ozet.csv beş satır, gorev.csv iş parçacığı başına bir satır içerir. deney1.log ile deney5.log olayları, aynı adlı TXT dosyaları o koşunun ayarlarını içerir. CSV dosyaları UTF-8, virgül ayraçlı ve nokta ondalıklıdır. Excel'de Veri → Metin/CSV'den ile açabilirsin.

## Senaryolar

| No | Üreticiler | Tüketiciler | Kapasite | Bağlantı |
|---|---|---|---|---|
| 1 | 2 × 10 ms | 2 × 10 ms | A 6 | A üretimi ve tüketimi |
| 2 | 10 × 10 ms | 10 × 10 ms | A 20 | A üretimi ve tüketimi |
| 3 | 4 × 10 ms | 5 × 10 ms | A 5, B 5 | İkişer üretici A ve B'ye yazar. C1 A'dan B'ye, C2 B'den A'ya aktarır. C3 ve C5 A'dan, C4 B'den tüketir. |
| 4 | 4 × 50 ms | 10 × 10 ms | A 5 | A üretimi ve tüketimi |
| 5 | 2 × 100 ms | 10 × 10 ms | A 5, B 5 | Üreticiler A'ya yazar. C1–C2 A'dan B'ye, C3–C8 B'den A'ya aktarır. C9–C10 A'dan tüketir. |

## Sonuçları okuma

- Verim, saniyede nihai tüketiciye ulaşan öğe sayısıdır. Örneğin bir öğe A'dan B'ye, sonra A'ya aktarılıp tüketilirse verim hesabında bir kez sayılır. islem_sn ise üretim, aktarım ve nihai tüketim işlemlerinin toplamını planlanan süreye böler.
- Ortalamada tüm görevlerin başarıyla tamamladığı istekler kullanılır. Bekleme, planlı uyku bittikten sonra başlar ve kilitler ile gerekli veri veya yer hazır olduğunda sona erer. Süre bittiğinde tamamlanmamış istekler bu ortalamaya katılmaz.
- Bloke süresi, pthread_cond_timedwait çağrılarında geçen sürelerin toplamıdır. Koşul kilidini yeniden alma süresini, deneydeki başlangıç buluşmasını ve zaman aşımını da kapsar. Doğrudan mutex alma bekleyişi ayrıca bu değere eklenmez. Eşzamanlı beklemeler toplandığı için toplam 60 saniyeyi aşabilir. Görev bazında ayrıntı gorev.csv içindedir.
- CPU yüzdesi, süreç CPU süresinin geçen gerçek süreye oranının 100 katıdır. Bir çekirdeğin tam kullanımı yüzde 100'dür. Günlük yazma maliyeti ölçüme dahildir.
- Kilit çekişmesi, meşgul bir tampon kilidiyle karşılaşan istek sayısıdır. Kilitlenme sıklığı, tespit sayısının dakika cinsinden planlanan süreye bölünmesiyle bulunur. Üç saniyelik test oranları raporda kullanılmamalıdır.
- Toplam üretim eksi nihai tüketim, A ve B'de kalan öğelerin toplamına eşit olmalıdır. Süre bitince tamponlar boşaltılmaz.
- src/kontrol.awk her günlüğü okuyarak FIFO sırasını, sayaçları, kapasiteyi, kilit sahipliğini, aktarımları, görev işlem sayılarını ve beklenen kilitlenme sayısını doğrular. Aynı sayıyı farklı üreticiler üretebildiğinden kontrol, öğe değerleri üzerinden yapılır.

## Kodun işleyişi

src/ayar.c bağlantı ve süreleri TXT dosyasından okur. t saniye, görev aralıkları milisaniyedir. 3–256 görev desteklenir. P1>A üretim, A>C1 tüketim, B>C3>A aktarım anlamına gelir. // ile açıklama eklenebilir.

src/main.c çalışma süresini monotonik saatle sınırlar. Milisaniye aralıkları için clock_nanosleep kullanılır. src/producer.c ve src/consumer.c görevleri başlatır. src/common/tampon.c dairesel kuyruğu yönetir. Paylaşılan koşul kilidi tampon değişikliklerini ve bildirimleri sıralar. src/olcum.c her iş parçacığı için ayrı sayaç tutar ve pthread_join sonrasında özet üretir.

src/kilit.c her tampon için ayrı mutex kullanır. Normalde önce A kilidi alınır. Deney 3'te --deadlock seçeneği ilk turda C1 ve C2'yi ters sırada kilit almaya yönlendirir. Bekleme grafiğinde her görev istediği kilidin sahibine bağlanır. Döngüyü kapatan görev veri değiştirmeden kilidini bırakır, karşı taraf ilerledikten sonra tekrar dener. Bir kez oluşturulan döngü doğal kilitlenme olasılığını ölçmez. Deney 5'teki döngüsel veri akışı kendiliğinden kilitlenme anlamına gelmez. Algılayıcı A ve B kilitlerini izler, tamponun boş veya dolu olmasını kilitlenme saymaz.
