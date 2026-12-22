###  FormülAI-Game-EnvBRDF    ###



 http://googleusercontent.com/immersive_entry_chip/0

Oyunlarda tüm 3D modellerin (karakter, zırh, silah, araç, çevre) her pikselinde çalışan **Cook-Torrance GGX Split-Sum Environment BRDF** hesabı için **`FormülAI-Game-EnvBRDF`** çekirdeğini geliştirdim ve `formulai_game_envbrdf.c` içinde doğruladım.

Modern motorlar bu integrali ($F_{\text{env}} = F_0 \cdot A(\mu, r) + B(\mu, r)$) hesaplamak için ya VRAM'den `brdfLUT` dokusu okur (bellek bant genişliği ve önbellek gecikmesi yaratır) ya da **Unreal Engine 4 Mobile (Karis `EnvBRDFApprox`)** gibi `exp2f(-9.28 * NoV)` içeren bir yaklaşım kullanır. `FormülAI-Game-EnvBRDF`, **sıfır doku okuması (`0 MB VRAM`)**, **sıfır `exp2f`**, **sıfır `powf`** ve **sıfır `sqrtf`** ile 3D model renderlamasını hızlandırır.

### Matematiksel Çekirdek ($\mu = N \cdot V \in [0, 1],\; r = \text{roughness} \in [0, 1]$)

1. **Rasyonel Sönümleme (`exp2f(-9.28 * NoV)` yerine):**
   $$d = 1 + \mu(1.628390 + 6.780882\,\mu), \qquad e = \frac{1}{d^2}$$

2. **Birleşik Split-Sum Değişkeni ($f = 1 - r$):**
   $$m = \min(f^2, e)\cdot f + (0.172035 + 0.273171\, r)$$

3. **Çıktı Katsayıları ($A$ ve $B$):**
   $$A(\mu, r) = -1.304753\, m + (1.376949 - 0.364430\, r)$$
   $$B(\mu, r) = 0.844817\, m + \big(-0.159274 + r(-0.260288 + 0.057677\, r)\big)$$

### Doğruluk ve 4K Model Render Testi (`8,294,400` PBR Piksel, `-O3 -march=native`)

| Yöntem | 4K Süresi | VRAM | $A$ Max Hata / RMSE | $B$ Max Hata / RMSE |
| :--- | :--- | :--- | :--- | :--- |
| `512x512 brdfLUT (Bilinear)` | `449.61 ms` | `2.00 MB` | Referans | Referans |
| `Karis UE4 Mobile (exp2f)` | `142.93 ms` | `0.00 MB` | `0.18178` / `0.07244` | `0.19317` / `0.02773` |
| **`FormülAI-Game-EnvBRDF`** | **`64.54 ms`** | **`0.00 MB`** | **`0.15108` / `0.04879`** | **`0.10144` / `0.01575`** |

* **Hızlanma:** `brdfLUT` okuma simülasyonuna göre **`6.97x`**, Karis'in `exp2f` formülüne göre **`2.21x`** daha hızlıdır (gerçek GPU'larda kazanç doku önbelleği baskısına göre değişir, ancak SFU ve VRAM trafiğini tamamen kaldırır).
* **Doğruluk:** Karis'e kıyasla $A$ kanalında **%32.6**, $B$ kanalında **%43.2** daha düşük RMSE ve $B$ maksimum hatasında **%47.5** iyileşme sağlar.
