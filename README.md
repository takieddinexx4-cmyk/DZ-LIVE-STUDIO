# DZ LIVE STUDIO

<!-- Arabic first / العربية أولًا -->

## العربية

**DZ LIVE STUDIO** برنامج بثّ مباشر أصلي لنظام Windows 10/11 (‏64-bit)،
مبني بـ C++20 و Qt 6 وواجهة QML، ويستخدم محرّك libobs (من مشروع OBS)
للمشاهد والمصادر والصوت والتسجيل والإخراج. الواجهة بالعربية (RTL)
والإنجليزية والفرنسية.

الهدف: تجهيز بثّك (مشاهد، كاميرا، شاشة، صور، نصوص، صوت) من برنامج واحد،
ثم إخراجه إلى TikTok LIVE بالطريقة المتاحة فعليًا لحسابك — دون وعود كاذبة.

### ما يعمل وما لا يعمل (بصدق)

| القدرة | الحالة |
|---|---|
| المشاهد والمصادر والمعاينة وخلاط الصوت والتسجيل | يعمل عبر libobs عند وجود `obs.dll` بجانب البرنامج |
| تشغيل البرنامج دون `obs.dll` | يفتح ويعرض حالة «المحرّك غير متاح» بدل التظاهر بالعمل |
| المسار A: إخراج TikTok أصلي للشركاء | **غير متاح** — بانتظار موافقة شراكة TikTok |
| المسار B: كاميرا/صوت افتراضي إلى TikTok LIVE Studio | فحص مسبق وكشف حالة فقط في 1.0.0؛ تعريف الكاميرا الافتراضية غير مدمج، وقبول LIVE Studio غير مضمون |
| RTMP يدوي | متاح إذا زوّدت بنفسك خادمًا ومفتاحًا من مصدر مخوّل |
| تسجيل الدخول بـ QR (TikTok Login Kit) | يحتاج Auth Broker تستضيفه بنفسك؛ غير مستضاف جاهزًا، والسرّ لا يوجد في البرنامج أبدًا |
| أحداث التعليقات/الهدايا | مزوّد المجتمع معطّل افتراضيًا؛ لا بيانات وهمية، وأحداث الاختبار موسومة TEST |

### الرفع إلى GitHub (ملخص)

1. أنشئ مستودعًا جديدًا في GitHub.
2. ارفع ملف `DZ-LIVE-STUDIO.zip` كما هو إلى جذر المستودع (دون فكّ ضغطه).
3. أنشئ ملف `.github/workflows/dz-live-studio.yml` والصق فيه نص الـ workflow المرفق مع التسليم.
4. من تبويب **Actions** شغّل البناء أو ادفع أي تعديل؛ عند النجاح حمّل الحزمة من **Artifacts** أو **Releases**.
5. للتحديث لاحقًا: استبدل ملف ZIP بنسخة أحدث وادفع.

الخطوات الكاملة بالعربية والإنجليزية: [docs/CI_GITHUB.md](docs/CI_GITHUB.md).

### قواعد الأمان

- لا يطلب البرنامج كلمة مرور TikTok أبدًا.
- لا يجمع ولا يخزّن Cookies أو رموز جلسة، ولا يستخدمها.
- لا هندسة عكسية لعملاء TikTok، ولا انتحال لبرنامج TikTok LIVE Studio.
- لا بيانات بثّ وهمية تُعرض على أنها حقيقية.

---

## English

**DZ LIVE STUDIO** is a native Windows 10/11 x64 live-streaming application
built with C++20, Qt 6 (QML UI, Arabic RTL / English / French), and the
libobs engine from the OBS Project for scenes, sources, audio, recording,
and output.

Prepare your show (scenes, camera, screen, images, text, audio) in one app,
then send it to TikTok LIVE through whichever output path is genuinely
available to your account — with honest states, never faked ones.

### Capability table (honest)

| Capability | Status |
|---|---|
| Scenes, sources, preview, audio mixer, recording | Works via libobs when `obs.dll` is next to the executable |
| Running without `obs.dll` | App opens and shows an engine-unavailable state |
| Path A: native TikTok partner output | **Unavailable** — awaiting TikTok partner approval |
| Path B: virtual camera/audio into TikTok LIVE Studio | Preflight detection/status only in 1.0.0; virtual camera driver/filter not bundled; acceptance by LIVE Studio not guaranteed |
| Manual RTMP | Available with your own server/key from an authorized source |
| QR login (TikTok Login Kit) | Needs a self-hosted Auth Broker; not hosted for you; the secret never ships in the app |
| Comment/gift events | Community provider disabled by default; no fake data; TEST events labeled |

### GitHub upload (summary)

1. Create a new GitHub repository.
2. Upload `DZ-LIVE-STUDIO.zip` as-is to the repository root (do not unzip).
3. Create `.github/workflows/dz-live-studio.yml` and paste the workflow text
   supplied with the delivery.
4. Run it from the **Actions** tab (or push); download the result from
   **Artifacts** or **Releases**.
5. To update later: replace the ZIP with a newer one and push.

Full steps: [docs/CI_GITHUB.md](docs/CI_GITHUB.md).

### Building from source

See [BUILDING.md](BUILDING.md) (Windows local build, CI build, and the
Linux core-only verification build).

### Security rules

- The app never asks for your TikTok password.
- It never collects, stores, or uses cookies or session tokens.
- No reverse engineering of TikTok clients; no impersonation of TikTok
  LIVE Studio.
- No fake live data presented as real.

### License

GPL-2.0-or-later. See [LICENSE](LICENSE) and [LICENSES/](LICENSES/).
DZ LIVE STUDIO is not affiliated with TikTok, ByteDance, or the OBS Project.
