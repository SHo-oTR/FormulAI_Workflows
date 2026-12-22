# FormülAI-RatInv9: Maksimum CPU Hızlandırmalı Çarpımsal Rasyonel Ters Ölçekleme Optimize Edicisi

**FormülAI-NS v10**'un genetik programlama (GP AST) motoru, hariç tutulan önceki 8 modelin (`FormülAI-Opt`, `FormülAI-GP2`, `FormülAI-GP3`, `FormülAI-Lite4`, `FormülAI-L1`, `FormülAI-Secant6`, `FormülAI-Fast7`, `FormülAI-Linf8`) tamamından bağımsız olarak, sıfır `sqrt()`, sıfır `beta^t` yanlılık düzeltmesi ve sıfır `np.clip` kullanan **FormülAI-RatInv9** yasasını keşfetmiştir.

## 1. Keşfedilen Matematiksel Denklem

GP motoru (`7.96 s` keşif süresi, ağaç boyutu `1`, uygunluk skoru `-6.4629`), tek bir birincil terime indirgenen en sade kararlı yasayı seçmiştir:

$$
m_t = \beta_1 m_{t-1} + (1 - \beta_1) g_t \quad (\beta_1 = 0.9)
$$

$$
d_t = d_{t-1} \cdot \frac{1.002}{1.0 + 0.002\,|g_t \odot d_{t-1}|}
$$

$$
\Phi(u_t, z_t) = u_t = m_t \odot d_t
$$

$$
x_{t+1} = (1 - \eta \lambda)\,x_t - \eta\,u_t \quad (\eta = 0.05,\; \lambda = 10^{-3})
$$

Çarpımsal rasyonel ölçek çarpanı $d_t$, denge noktasında $|g_t \odot d_t| = 1 \implies d_t \approx 1/|g_t|$ koşulunu sağlar; büyük gradyan sıçramalarında anında küçülürken küçük gradyanlarda en fazla $\%0.2$ oranında büyüyerek uzun hafızalı diyagonal ön-koşullama üretir.

## 2. CPU Hızlanması ve Doğrulama

`MathematicalVerifier` denge noktası sapması `0.00e+00` (tam simetrik ve sıfır-sürüklenmeli) olarak ölçülmüştür.

| Ölçüt | AdamW | FormülAI-RatInv9 | Kazanç |
| :--- | :--- | :--- | :--- |
| Küçük Boyut (2D/10D, 4×350 adım) | `7.92 ms` | `7.73 ms` | **+%2.3** |
| Büyük Vektör (`100.000` param, 50 adım) | `57.41 ms` | `31.52 ms` | **1.82x hızlı (+%45.1)** |

Hız kazancının kaynağı, `sqrt()` ve `beta^t` kuvvet işlemlerinin kaldırılması ve `100.000` parametreli döngüde önceden ayrılmış `out=buf` bellek tamponlarıyla sıfır-tahsisli (zero-alloc) satır-içi vektör güncellemesi yapılmasıdır.

## 3. Yakınsama Kıyaslaması (`350` Adım, `lr = 0.05`)

| Test Yüzeyi | AdamW | FormülAI-RatInv9 | İyileşme |
| :--- | :--- | :--- | :--- |
| T1: Rosenbrock Vadisi (Eğitim) | `8.300e-01` | `8.915e-04` | **%99.89** |
| T2: Anizotropik $\kappa=10^4$ (OOD) | `9.986e-13` | `5.986e-13` | **%40.05** |
| T3: Gürültülü Vadi (OOD, Son 50 Ort.) | `9.872e-02` | `9.949e-02` | %-0.78 (başa baş) |
| T4: Beale Yüzeyi (OOD) | `8.753e-03` | `8.938e-06` | **%99.90** |

**Ödünleşim (Trade-off):** `T1`, `T2` ve `T4` yüzeylerinde AdamW'ye kıyasla hem çok daha düşük kayıp hem de `1.82x` vektörel CPU hızlanması elde edilirken, yüksek gürültülü `T3` vadisinde AdamW ile istatistiksel olarak başa baş (`%-0.78`) kalınmıştır.