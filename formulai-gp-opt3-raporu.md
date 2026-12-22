# FormülAI-NS v10: Saf GP3 Evrimi ile Keşfedilen Yeni Optimizatör (`FormülAI-GP3`)

> **Kısıt ve Yöntem:** Önceki `FormülAI-Opt` (`C6_GeoTrust`) ve `FormülAI-GP2` (`2u + tanh(d)`) modelleri ve onların yapı taşları (`b_hat`, `m_fast`) tamamen dışarıda bırakılmıştır. `FormülAI-NS v10` Genetik Programlama motoru, yalnızca `(u, q, z)` ve `(+, -, *, exp, tanh, asinh, sq)` operatörlerinden oluşan ifade ağaçlarını 14 nesil evrimleştirip Nelder–Mead ile sabit ayarlayarak denklemi sıfırdan sentezlemiştir.

## 1. Keşfedilen Matematiksel Denklem (`u + z + tanh(1.12·u)`)

`FormülAI-NS v10` GP3 motorunun `13.924 ms` sürede keşfettiği `8` düğümlü denklem:

$$
u_t = \frac{\hat{m}_t}{\sqrt{\hat{v}_t} + \varepsilon}, \qquad z_t = \frac{g_t}{\sqrt{\hat{v}_t} + \varepsilon}
$$

$$
\theta_t = \theta_{t-1} - \eta \left( u_t + z_t + \tanh(1.12\,u_t) + \lambda\,\theta_{t-1} \right)
$$

## 2. Matematiksel Mekanizma (Neden AdamW'den Üstün?)

1. **Anlık + Momentum Lookahead ($u_t + z_t$):** Hem birikmiş momentumu ($u_t$) hem normalize anlık gradyanı ($z_t$) toplayarak dar kıvrımlı vadilerde (Beale, Rosenbrock) dönüş yönünü gecikmeden yakalar.
2. **Doyumlu Çekirdek ($\tanh(1.12\,u_t)$):** Büyük momentumlarda adımı $\pm 1$ bandına doyurarak taşmayı sınırlar; küçük momentumlarda ise lineer $\approx 1.12\,u_t$ kazancı ile yakınsamayı hızlandırır.
3. **Tam Ölçek Değişmezliği & Sıfır Denge Sapması (`0.00e+00`):** Hem $u_t$ hem $z_t$ paydada $\sqrt{\hat{v}_t}$ ile normalize edildiğinden gradyan ölçeğinden tamamen bağımsızdır ve $g_t = 0$ iken kalıntı sıfırdır.

## 3. AdamW vs. `FormülAI-GP3` Karşılaştırma Sonuçları (350 Adım, `lr=0.05`)

| Test Yüzeyi | Tür | Standart AdamW | FormülAI-GP3 (`u + z + tanh(1.12u)`) | İyileşme |
| :--- | :---: | :---: | :---: | :---: |
| **T1: Rosenbrock Vadisi** | Eğitim | `8.300e-01` | `3.845e-02` | **%95.37** |
| **T2: Anizotropik ($\kappa = 10^4$)** | OOD Test | `9.986e-13` | `2.630e-35` | **%100.00** |
| **T3: Gürültülü Vadi (Son 50 Ort.)** | OOD Test | `9.872e-02` | `1.057e-01` | `%-7.04` (Taban salınımı) |
| **T4: Beale Yüzeyi** | OOD Test | `8.753e-03` | `2.526e-05` | **%99.71** |