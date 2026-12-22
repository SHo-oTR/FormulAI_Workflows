###   FormülAI-Game-SpecPow   ###


http://googleusercontent.com/immersive_entry_chip/0

Oyun renderlamasında speküler parlama (*Blinn-Phong*), saç/kürk ışıldaması (*Kajiya-Kay*), *ClearCoat* ve kenar ışığı (*Rim Lighting*) aşamalarında her pikselde çağrılan $x^p$ ($x \in [0, 1],\; p \in [4, 256]$) üs fonksiyonu için **`FormülAI-Game-SpecPow`** çekirdeğini geliştirdim ve `formulai_game_specpow.c` içinde doğruladım.

Donanım `powf(x, p)` işlemini `exp2(p * log2(x))` üzerinden iki pahalı SFU adımıyla çözer; literatürdeki klasik **Schlick (1994)** rasyonel yaklaşımı ise $p \ge 16$ değerlerinde **%18.8–%20.3** hata yaparak parlama halkasını bozar. `FormülAI-Game-SpecPow`, **sıfır `powf`, sıfır `expf`, sıfır `logf` ve sıfır bit-cast** ile hem tüm shader dillerinde doğrudan çalışır hem de hatayı %0.37'nin altına indirir.

### Matematiksel Çekirdek ($x \in [0, 1],\; p \in [4, 256]$)

Materyal sabitleri shader başına (veya uniform olarak) bir kez hesaplanır ($q = 0.25p,\; k_1 = q - 1 \ge 0$):

$$k_2 = k_1\big(0.69379205 + 0.59637354\, k_1\big)$$

Piksel başına yalnızca 4 çarpma + 1 bölme uygulanır ($t = 1 - x$):

$$y = \frac{x}{1 + t\big(k_1 + k_2 t\big)}, \qquad x^p \approx (y^2)^2$$

($p = 4$ iken $k_1 = k_2 = 0 \implies y = x \implies y^4 = x^4$ tam eşittir; $k_1, k_2 \ge 0$ olduğundan payda asla sıfır veya negatif olmaz.)

### Doğruluk ve Hız Testi (20,000,000 Piksel Render Hesabı, `-O3 -march=native`)

| Üs ($p$) | `FormülAI` Max Hata | `FormülAI` RMSE | `Schlick (1994)` Max Hata |
| :--- | :--- | :--- | :--- |
| `4` | **`5.96e-08`** | `1.82e-08` | `1.43e-01` (%14.3) |
| `16` | `3.50e-03` | `1.51e-03` | `1.88e-01` (%18.8) |
| `64` | `3.70e-03` | `8.75e-04` | `2.00e-01` (%20.0) |
| `256` | `3.71e-03` | `4.49e-04` | `2.03e-01` (%20.3) |

* **`Exact powf(x, p)`:** `122.14 ms`
* **`FormülAI-Game-SpecPow` (dinamik $p$):** **`17.76 ms`** (**`6.88x` hızlanma**)
* **`FormülAI-Game-SpecPow` (uniform $k_1, k_2$):** **`16.00 ms`** (**`7.63x` hızlanma**, Schlick'e göre **`54.5x` daha düşük maksimum hata**)

Bu çekirdeği doğrudan HLSL/GLSL *Kajiya-Kay* saç shader'ına veya çoklu ışık *Blinn-Phong* materyal fonksiyonuna uyarlamamı ister misiniz?

