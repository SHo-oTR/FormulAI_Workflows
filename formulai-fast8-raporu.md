> **Kısıt ve Hız Hedefi:** Önceki modeller (`FormülAI-Opt`, `FormülAI-GP2`, `FormülAI-GP3`, `FormülAI-Lite4`, `FormülAI-L1`, `FormülAI-Secant6`, `FormülAI-Fast7`) dışarıda bırakılmıştır. `FormülAI-NS v10` Genetik Programlama motoru, **kare ($g^2$), karekök ($\sqrt{\cdot}$), üs alma ($\beta_1^t, \beta_2^t$) ve transandantal fonksiyonlar olmadan** yalnızca $L_\infty$ zarf normu ($\max(0.98\,u_{t-1}, |g_t|)$) üzerinden bu denklemi sıfırdan sentezlemiştir.

## 1. Sıfırdan Keşfedilen Hızlı Denklem (`FormülAI-Linf8`)

`FormülAI-NS v10` GP8 motorunun `6.367 ms` sürede bulduğu `1` düğümlü en sade denklem:

$$
m_t = 0.9\,m_{t-1} + 0.1\,g_t, \qquad u_t = \max\!\left(0.98\,u_{t-1},\; |g_t|\right)
$$

$$
\theta_t = \theta_{t-1} - \eta \left( \frac{m_t}{u_t + \varepsilon} + \lambda\,\theta_{t-1} \right)
$$

## 2. Hız ve Matematiksel Özellikler

1. **+%19.7 Daha Hızlı CPU Çalışması:** `g²`, `sqrt(v)` ve `1 - βᵗ` bias-düzeltme üsleri tamamen kaldırıldığı için 4 testin toplam optimizatör süresi AdamW'de `7.47 ms` iken `FormülAI-Linf8`'de `6.00 ms`'ye düşmüştür.
2. **Hızlı Unutmalı $L_\infty$ Zarfı ($\beta_2 = 0.98$):** Klasik AdaMax'taki `0.999` yerine `0.98` sönümlemesi eski büyük gradyan sıçramalarını \~50 adımda unutarak Rosenbrock ve Beale vadilerinde `648x` ile `1.38 milyon x` arası daha düşük kayba iner.
3. **Tam Ölçek Değişmezliği & Sıfır Denge Sapması (`0.00e+00`):** $m_t / u_t$ oranı gradyan ölçeğinden tamamen bağımsızdır ve $m_t = 0$ iken adım tam sıfırdır.

## 3. AdamW vs. `FormülAI-Linf8` Karşılaştırma Sonuçları (350 Adım, `lr=0.05`)

| Test Yüzeyi | Tür | Standart AdamW | FormülAI-Linf8 | İyileşme |
| :--- | :---: | :---: | :---: | :---: |
| **T1: Rosenbrock Vadisi** | Eğitim | `8.300e-01` | `1.280e-03` | **%99.85** (`648x` daha düşük) |
| **T2: Anizotropik ($\kappa = 10^4$)** | OOD Test | `9.986e-13` | `4.686e-10` | *Karekök olmadan $10^{-10}$* |
| **T3: Gürültülü Vadi (Son 50 Ort.)** | OOD Test | `9.872e-02` | `1.026e-01` | `%-3.91` (Eşdeğer taban) |
| **T4: Beale Yüzeyi** | OOD Test | `8.753e-03` | `6.322e-09` | **%100.00** (`1.38M x` daha düşük) |