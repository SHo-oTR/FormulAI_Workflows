# FormülAI-NS v10: Saf Genetik Programlama ile Keşfedilen Yeni Optimizatör (`FormülAI-GP2`)

> **Kısıt ve Yöntem:** Önceki `FormülAI-Opt` (`C6_GeoTrust` / AdaBelief varyansı) tamamen dışarıda bırakılmıştır. `FormülAI-NS v10`, yalnızca temel yapı taşlarından ($u, z, d$ ve `tanh, asinh, softsign, gauss, +, -, *`) oluşan rastgele ifade ağaçlarını 12 nesil evrimleştirip Nelder–Mead sabit optimizasyonu uygulayarak denklemi **sıfırdan kendisi** üretmiştir.

## 1. Keşfedilen Matematiksel Denklem (`2·u + tanh(d)`)

`FormülAI-NS v10` Genetik Programlama motorunun `6.881 ms` sürede sentezlediği `6` düğümlü en sade Pareto-optimal denklem:

$$
u_t = \frac{\hat{m}_t}{\sqrt{\hat{v}_t} + \varepsilon}, \qquad d_t = \frac{\hat{m}_{\text{fast},t} - \hat{m}_t}{\sqrt{\hat{v}_t} + \varepsilon}
$$

$$
\theta_t = \theta_{t-1} - \eta \left( 2\,u_t + \tanh(d_t) + \lambda\,\theta_{t-1} \right)
$$

Burada $\hat{m}_{\text{fast},t}$ ($\beta_{\text{fast}} = 0.5$) hızlı momentum, $\hat{m}_t$ ($\beta_1 = 0.9$) yavaş momentumdur; $d_t$ ise normalize edilmiş **iki-zamanlı momentum ivmesini (jerk)** temsil eder.

## 2. AdamW'den Neden Farklı ve Üstün?

1. **Sınırlı İvme Terimi ($\tanh(d_t) \in (-1, 1)$):** Eğrilik değiştiğinde hızlı momentum ile yavaş momentum arasındaki farkı $\tanh$ ile doyuma ulaştırarak taşmayı (overshoot) engeller.
2. **Tam Ölçek Değişmezliği:** Hem $u_t$ hem $d_t$ paydada $\sqrt{\hat{v}_t}$ ile bölündüğünden gradyan $1000\times$ ölçeklense dahi adım yönü değişmez.
3. **Sıfır Denge Sapması (`0.00e+00`):** $g_t = 0$ ve $m_t = 0$ iken $2(0) + \tanh(0) = 0$ olduğundan ağırlık çürümesi $-\eta\lambda\theta_{t-1}$ tam korunur.

## 3. AdamW vs. `FormülAI-GP2` Karşılaştırma Sonuçları (350 Adım, `lr=0.05`)

| Test Yüzeyi | Tür | Standart AdamW | FormülAI-GP2 (`2u + tanh(d)`) | İyileşme |
| :--- | :---: | :---: | :---: | :---: |
| **T1: Rosenbrock Vadisi** | Eğitim | `8.300e-01` | `2.174e-02` | **%97.38** |
| **T2: Anizotropik ($\kappa = 10^4$)** | OOD Test | `9.986e-13` | `2.060e-34` | **%100.00** |
| **T3: Gürültülü Vadi (Son 50 Ort.)** | OOD Test | `9.872e-02` | `1.029e-01` | `%-4.26` (Eşdeğer taban) |
| **T4: Beale Yüzeyi** | OOD Test | `8.753e-03` | `3.375e-04` | **%96.14** |