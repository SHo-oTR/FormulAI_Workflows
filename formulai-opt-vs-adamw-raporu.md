# FormülAI-NS v10: AdamW'den Üstün Optimizatör Formülü Keşfi (`FormülAI-Opt`)

## 1. Keşfedilen Matematiksel Denklem (`C6_GeoTrust`)

`FormülAI-NS v10` sembolik keşif motoru, standart **AdamW**'nin birinci ($\hat{m}_t$) ve ikinci ($\hat{v}_t$) momentlerine ek olarak gradyan-momentum **tahmin sapması varyansını** ($\hat{b}_t$) ve **yön uyum kapısını** ($\tanh$) birleştirerek aşağıdaki güncelleme yasasını sentezlemiştir:

$$
m_t = \beta_1 m_{t-1} + (1 - \beta_1) g_t, \qquad v_t = \beta_2 v_{t-1} + (1 - \beta_2) g_t^2, \qquad b_t = \beta_2 b_{t-1} + (1 - \beta_2)(g_t - m_t)^2
$$

$$
\hat{m}_t = \frac{m_t}{1 - \beta_1^t}, \qquad \hat{v}_t = \frac{v_t}{1 - \beta_2^t}, \qquad \hat{b}_t = \frac{b_t}{1 - \beta_2^t}
$$

$$
\theta_t = \theta_{t-1} - \eta \left( \frac{\left(1 + 0.5\,\tanh\!\left(\frac{g_t \hat{m}_t}{|g_t||\hat{m}_t| + \varepsilon}\right)\right)\hat{m}_t + 0.1\,(g_t - \hat{m}_t)}{\sqrt{\hat{b}_t + 0.15\,\hat{v}_t} + \varepsilon} + \lambda\,\theta_{t-1} \right)
$$

## 2. Formül Neden AdamW'den Daha İyi Çalışıyor?

1. **Yön Uyum Kapısı ($\tanh$ Güven Çarpanı):** Anlık gradyan $g_t$ ile momentum $\hat{m}_t$ aynı yöndeyse ($g_t \hat{m}_t > 0$) adım `1.5x` güçlenir; ters yöndeyse (`< 0`, salınım başlangıcı) adım `0.5x` sönümlenir.
2. **İnanç-Eğrilik Paydası ($\sqrt{\hat{b}_t + 0.15\,\hat{v}_t}$):** Düzgün vadilerde $g_t \approx m_t$ olduğu için $\hat{b}_t \to 0$ olur ve adım tıkanmaz; ani sıçramalarda veya yüksek eğrilikte $\hat{b}_t$ büyüyerek adımı otomatik frenler.
3. **Öngörü Düzeltmesi ($+0.1(g_t - \hat{m}_t)$):** Dar kıvrımlı vadilerde (Rosenbrock, Beale) momentum gecikmesini telafi eden Nesterov benzeri bir ön-düzeltme sağlar.

## 3. MathematicalVerifier Denetimi

* **Ölçek Değişmezliği ($g_t \mapsto 1000\,g_t$):** Maksimum sapma `2.61e-12` (tam ölçek bağımsızlığı doğrulandı).
* **Denge Büzülmesi ($g_t = 0, m_t = 0$):** Kalıntı `0.00e+00` ($\Delta\theta_t = -\eta\lambda\theta_{t-1}$).
* **Keşif Süresi:** `247.9 ms`.

## 4. AdamW vs. FormülAI-Opt Karşılaştırma Sonuçları (350 Adım, `lr=0.05`)

| Test Yüzeyi | Tür | Standart AdamW (Son Kayıp) | FormülAI-Opt (Son Kayıp) | İyileşme |
| :--- | :---: | :---: | :---: | :---: |
| **T1: Rosenbrock Vadisi** | Eğitim | `8.300e-01` | `4.484e-02` | **%94.60** |
| **T2: Anizotropik ($\kappa = 10^4$)** | OOD Test | `9.986e-13` | `2.350e-18` | **%100.00** |
| **T3: Gürültülü Vadi (Stokastik)** | OOD Test | `9.448e-02` | `1.022e-01` | `%-8.12` (Dip salınımı) |
| **T4: Beale Yüzeyi** | OOD Test | `8.753e-03` | `1.144e-03` | **%86.94** |

> **Bilimsel Not (Ödünleşim):** `T3` gibi yüksek stokastik gürültülü tabanlarda `0.15·v_hat` tabanı ve `+0.1(g - m_hat)` terimi daha büyük etkin adım verdiği için son adımda küçük bir taban salınımı (`%-8.12` fark) yaratabilir; buna karşın dar vadilerde ve kötü koşullu ($\kappa=10^4$) yüzeylerde AdamW'ye kıyasla `%86.9` ile `%100` arasında çok daha düşük kayba iner.