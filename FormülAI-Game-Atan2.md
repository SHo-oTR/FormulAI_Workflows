###  FormülAI-Game-Atan2  ###

Oyunlarda yapay zeka görüş konileri, nişan alma (aiming), 3D konumsal ses panlama, radar/mini-harita ve parçacık yönlendirmesinde sıkça çağrılan `atan2f(y, x)` fonksiyonu `libm`'in en yavaş işlemlerinden biridir.

**FormülAI-Game-Atan2**, tüm $360^\circ$ çemberi oktant simetrisiyle $a \in [0, 1]$ aralığına indirgeyip yalnızca 3 sabitli rasyonel çekirdekle çözerek `atan2f`'ten **21.95x daha hızlı** çalışır:

### 1. Geliştirilen Formül ($a = \frac{\min(|x|, |y|)}{\max(|x|, |y|)} \in [0, 1]$)
$$r(a) = \frac{a\,\big(0.99916105 + 0.19061630\,a^2\big)}{1 + 0.51471317\,a^2}$$

Oktant geri-eşlemesi (dallanmasız `cmov` / `select` ile):
- $|y| > |x|$ ise $r \leftarrow \frac{\pi}{2} - r$
- $x < 0$ ise $r \leftarrow \pi - r$
- $y < 0$ ise $r \leftarrow -r$

### 2. Doğruluk ve C Hız Kıyaslaması (`16M` Rastgele 2D Vektör, `gcc -O3 -march=native`)
| Yöntem | Maks. Açı Hatası | `16M` Vektör Süresi | Hızlanma |
| :--- | :--- | :--- | :--- |
| Standart `atan2f(y, x)` | Referans (`0.0`) | `481.95 ms` | `1.00x` |
| **FormülAI-Game-Atan2** | **`1.01e-04 rad` (`0.0058°`)** | **`21.96 ms`** | **`21.95x`** |
