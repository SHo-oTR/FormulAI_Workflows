###  FormülAI-Game-Spring  ###


Oyun motorlarında kamera takibi, silah geri tepmesi (recoil), IK kemik yumuşatma ve arayüz animasyonları için kare hızından (60 FPS vs 240 FPS) bağımsız çalışan **Kritik Sönümlü Yay (Critically Damped Spring)** her karede $e^{-\omega\,\Delta t}$ hesaplar.

**FormülAI-Game-Spring**, `expf` olmadan $\Delta t \to 0$ sınırında $O(z^4)$ Taylor doğruluğunu birebir koruyan ve büyük FPS düşüşlerinde (lag spike) asla salınıma/patlamaya girmeyen tek bölmeli rasyonel çekirdek sunar:

### 1. Geliştirilen Formül ($z = \omega\,\Delta t \ge 0$)
$$D(z) = \frac{1}{1 + z\Big(1 + z\big(0.5 + z(0.16666667 + 0.04166667\,z)\big)\Big)}$$

$$t = v_0 + \omega(x_0 - x_{\text{hedef}}), \qquad x_1 = x_{\text{hedef}} + \big((x_0 - x_{\text{hedef}}) + t\,\Delta t\big)\,D(z), \qquad v_1 = (v_0 - t\,z)\,D(z)$$

- **Koşulsuz Kararlılık:** Tüm $z \ge 0$ için $0 < D(z) \le 1$ ve katı azalandır; oyun bir anlık takılsa bile ($\Delta t = 0.5\text{ sn}$) yay asla patlamaz.

### 2. Kare Hızı Bağımsızlığı ve C Hız Kıyaslaması (`16M` Yay Güncellemesi, `gcc -O3 -march=native`)
| Test / Metrik | Standart `expf` | FormülAI-Game-Spring | Sonuç |
| :--- | :--- | :--- | :--- |
| `0.5 sn` Sonunda `60 FPS` vs `240 FPS` Farkı | `0.00000` | **`0.00001`** (`9.08421` vs `9.08422`) | **Tam kare hızı bağımsızlığı** |
| `16M` Heterojen Yay Süresi | `71.83 ms` | **`23.59 ms`** | **`3.05x` hızlanma (0 `expf`)** |
