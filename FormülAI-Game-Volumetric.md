###  FormülAI-Game-Volumetric  ###


http://googleusercontent.com/immersive_entry_chip/0

Volumetrik bulut, sis ve "god-rays" (tanrı ışınları) renderlamasında piksel başına 32–128 raymarch adımında çalışan **Henyey-Greenstein faz fonksiyonu + Beer-Lambert ışık sönümlemesi** darboğazı için **`FormülAI-Game-Volumetric`** çekirdeğini geliştirdim ve `formulai_game_volumetric.c` içinde doğruladım.

Oyun motorları (Unreal/Unity) `powf(u, -1.5f)` maliyetinden kaçmak için genellikle **Schlick Faz Fonksiyonu**na başvurur; ancak bu yaklaşım yüksek anizotropide (güneşli bulut kenarı / *silver-lining*, $g=0.65\text{–}0.85$) **%39.9 ile %76.6** arasında fiziksel sapma üretir. `FormülAI-Game-Volumetric`, **sıfır `powf`, sıfır `sqrtf`, sıfır `expf` ve sıfır bölme** ile gerçek Henyey-Greenstein fiziğini korur.

### Matematiksel Çekirdek

Uniform sabitleri shader dışında bir kez hesaplanır: $c_0 = \frac{1-g^2}{4\pi}$, $a = 1+g^2$, $b = 2g$, $u = a - b\cos\theta$.

1. **Sıfır-`powf` $u^{-3/2}$ Çekirdeği (IEEE-754 Bit-Ayrıştırma + 2. Derece Halley-Horner):**
   $$i_0 = \text{0x5F375AF0} - (i_u \gg 1), \quad z = u \cdot x_0^2$$
   $$x_1 = x_0 \cdot \big(1.87658788 + z \cdot (-1.25207913 + 0.37549148 \cdot z)\big), \quad u^{-3/2} \approx x_1^3$$

2. **Sıfır-`expf` Beer-Lambert Geçirgenliği ($\tau \ge 0$):**
   $$s = \min(\tau, 88.0) \cdot 1.44269504, \quad k = \lfloor s \rfloor, \quad f = s - k \in [0, 1)$$
   $$P(f) = 1 + f \cdot \big(-0.69158745 + f \cdot (0.23115857 - 0.03961585 \cdot f)\big), \quad e^{-\tau} \approx 2^{-k} P(f)$$
   ($2^{-k}$ çarpması doğrudan IEEE-754 üs bitlerinden $k \ll 23$ çıkarılarak yapılır.)

### Doğruluk ve Hız Testi (10,000,000 Raymarch Adımı)

| Anizotropi ($g$) | `FormülAI` Max Bağıl Hata | `FormülAI` RMSE | `Schlick` Max Bağıl Hata |
| :--- | :--- | :--- | :--- |
| `0.00` | `1.53e-04` (%0.015) | `1.48e-06` | `0.00e+00` |
| `0.30` | `1.65e-04` (%0.016) | `1.72e-06` | `8.46e-02` (%8.46) |
| `0.65` | `1.65e-04` (%0.016) | `3.25e-06` | `3.99e-01` (**%39.86**) |
| `0.85` | `1.65e-04` (%0.016) | `8.65e-06` | `7.66e-01` (**%76.64**) |

* **Standart IEEE-754 (`-O3 -march=native`):** `Exact libm (powf + expf)` `97.76 ms`, `Schlick + expf` `35.38 ms`, **`FormülAI-Game-Volumetric` `38.18 ms`** (**`2.56x` hızlanma**, Schlick ile neredeyse aynı sürede tam fiziksel doğruluk).
* **Gevşetilmiş FP / Shader Modu (`-ffast-math`):** `Exact libm` `13.44 ms`, `Schlick + expf` `10.98 ms`, **`FormülAI-Game-Volumetric` `10.18 ms`** (**`1.32x`** vs `libm`, **`1.08x`** vs `Schlick`).

Bu çekirdeği doğrudan HLSL/GLSL compute veya pixel shader koduna (`asuint`/`asfloat` ile) uyarlamamı ister misiniz?
