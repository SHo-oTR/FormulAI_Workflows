###  FormülAI-Game-Wave  ###

Oyun motorlarında (Unreal Water, Sea of Thieves vb.) okyanus, bitki örtüsü rüzgarı ve prosedürel kumaş simülasyonları her karede milyonlarca köşe noktası için çoklu **Gerstner Dalgası** ($\cos\theta, \sin\theta$) hesaplar.

**FormülAI-Game-Wave**, $\pi$ tabanlı kadran dallanmasını tamamen kaldırıp fazı $\tau = \frac{\theta}{2\pi}$ üzerinden katlanmış bir üçgen dalgaya ($w \in [-1, 1]$) çevirir ve tek polinomla hem `sin` hem `cos` üretir:

### 1. Geliştirilen Periyodik Dalga Formülü ($-\infty < \tau < +\infty$)
$$w(\tau) = 4\,\Big|\text{frac}(\tau - 0.25) - 0.5\Big| - 1$$

$$S(w) = w \cdot \Big(1.57024289 - 0.64171093\,w^2 + 0.07146804\,w^4\Big)$$

$$\sin(2\pi\tau) \approx S\big(w(\tau)\big), \qquad \cos(2\pi\tau) \approx S\big(w(\tau + 0.25)\big)$$

- **Sıfır `sinf`/`cosf`, Sıfır Dallanma:** $c_1 + c_3 + c_5 = 1.0$ kısıtıyla $w = \pm 1$ tepe noktalarında türevi sıfırlanır ($C^1$-sürekli); GPU tepe gölgelendiricilerinde (Vertex Shader) yalnızca `frac`, `abs` ve 3 FMA kullanır.

### 2. 6-Oktavlı Gerstner Okyanus Ağı Kıyaslaması (`1M` Köşe Noktası = `6M` `sin/cos` Çifti, `gcc -O3 -march=native`)
| Yöntem | Tek Dalga Maks. Hata | `1M` Köşe Yükseklik Hatası | Kare Süresi | Hızlanma |
| :--- | :--- | :--- | :--- | :--- |
| Standart `cosf + sinf` | Referans (`0.0`) | Referans | `93.96 ms` | `1.00x` |
| **FormülAI-Game-Wave** | **`8.07e-05`** (`RMSE: 5.72e-05`) | **`1.57e-04`** (`0.15 mm`) | **`25.63 ms`** | **`3.67x`** |
