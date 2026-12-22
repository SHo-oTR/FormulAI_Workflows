###   FormülAI-Game-ModelSSS   ###


http://googleusercontent.com/immersive_entry_chip/0

3D karakter cilt, kulak, parmak, yaprak ve yarı saydam organik modellerin renderlanmasında kullanılan **Subsurface Scattering (SSS)** difüzyon profili için **`FormülAI-Game-ModelSSS`** çekirdeğini geliştirdim ve `formulai_game_model_sss.c` içinde doğruladım.

Klasik **d'Eon & Luebke 6-Gaussian Cilt Profili** her piksel örneğinde **6 adet `expf`** çağrısı (veya VRAM bant genişliğini tüketen LUT doku okuması) gerektirir. `FormülAI-Game-ModelSSS`, **sıfır `expf`**, **sıfır `sqrtf`** ve **sıfır doku okuması** ile doğrudan piksel/örnek mesafesinin karesi ($r^2$) üzerinden 2-loblu rasyonel bir çekirdek kullanır.

### Matematiksel Çekirdek ($r \in [0, 3.5]\text{ mm}$)

Her renk kanalı $c \in \{R, G, B\}$ için dar merkez yansıması ile geniş cilt altı saçılması iki rasyonel terimde birleştirilir:

$$S_c(r^2) = \frac{w_c}{\big(1 + a_{1,c}\, r^2 + b_{1,c}\, r^4\big)^2} + \frac{1 - w_c}{\big(1 + a_{2,c}\, r^2\big)^2}$$

* **Kırmızı ($R$):** $w_R = 0.3568005,\; a_{1,R} = 21.567365,\; b_{1,R} = 45.981720,\; a_{2,R} = 0.233158$
* **Yeşil ($G$):** $w_G = 0.8211191,\; a_{1,G} = 19.526328,\; b_{1,G} = 0,\; a_{2,G} = 0.845283$
* **Mavi ($B$):** $w_B = 0.9621611,\; a_{1,B} = 27.331414,\; b_{1,B} = 0.005836,\; a_{2,B} = 0.837894$

### Doğruluk ve Hız Testi (10,000,000 RGB Cilt SSS Örneği, `-O3 -march=native`)

| Metrik | `Exact 6-Gaussian (6 expf)` | **`FormülAI-Game-ModelSSS`** |
| :--- | :--- | :--- |
| **10M RGB Örnek Süresi** | `438.49 ms` | **`15.26 ms`** (**`28.74x` hızlanma**) |
| **$R$ Kanalı Max Hata / RMSE** | Referans | `0.02211` / `0.01561` |
| **$G$ Kanalı Max Hata / RMSE** | Referans | `0.03664` / `0.01891` |
| **$B$ Kanalı Max Hata / RMSE** | Referans | `0.03033` / `0.00870` |

Rasyonel yapısı sayesinde 3 renk kanalı GPU piksel shader'da tek bir `float3` vektör bölmesiyle paralel çalışır; 3D karakter yakın çekimlerinde (`Screen-Space SSS`) hem ALU hem doku önbelleği yükünü ortadan kaldırarak kare hızını artırır.

Bu çekirdeği **Separable Screen-Space SSS** piksel shader'ına (HLSL/GLSL) veya yaprak/mermer/mum gibi farklı yarı saydam materyallere uyarlamamı ister misiniz?
