# GitHub CI — Upload and Build / الرفع والبناء على GitHub

Delivery model: you upload **one ZIP as-is** plus **one workflow file**.
GitHub Actions (`windows-2022`) extracts the ZIP, runs
`scripts/ci/build.ps1 -Stage deps`, then `-Stage build`, and publishes the
portable ZIP (and installer when Inno Setup is available on the runner).

نموذج التسليم: ترفع **ملف ZIP واحدًا كما هو** و**ملف workflow واحدًا**،
وGitHub Actions يفكّ الضغط ويبني ويختبر ويغلّف تلقائيًا.

---

## العربية — خطوات دقيقة

### 1) إنشاء المستودع
1. ادخل إلى GitHub واضغط **New repository**.
2. اختر اسمًا مثل `DZ-LIVE-STUDIO`، واختر Private أو Public كما تريد.
3. اضغط **Create repository**. لا تضف README من GitHub (المشروع يحتوي واحدًا داخل ZIP).

### 2) رفع ملف ZIP كما هو
1. في صفحة المستودع اضغط **Add file** ثم **Upload files**.
2. اسحب ملف `DZ-LIVE-STUDIO.zip` كما هو — **دون فكّ ضغطه** — إلى جذر المستودع.
3. اضغط **Commit changes**.

### 3) إنشاء ملف الـ workflow
1. اضغط **Add file** ثم **Create new file**.
2. في خانة الاسم اكتب بالضبط: `.github/workflows/dz-live-studio.yml`
   (كتابة الشرطات المائلة تنشئ المجلدات تلقائيًا).
3. الصق نص الـ workflow المرفق مع التسليم كاملًا كما هو.
4. اضغط **Commit changes**.

### 4) تشغيل البناء
- يبدأ البناء تلقائيًا عند الدفع (push) إلى الفرع الرئيسي، أو يدويًا من
  تبويب **Actions** باختيار الـ workflow ثم **Run workflow**.
- تابع التقدم من تبويب **Actions**؛ العلامة الخضراء تعني نجاح البناء
  والاختبارات والتغليف.

### 5) تنزيل النتيجة
- من صفحة تشغيل الـ workflow الناجح، قسم **Artifacts**: حمّل الحزمة
  المحمولة `DZ-LIVE-STUDIO-<VERSION>-win64-portable.zip`.
- أو من قسم **Releases** إذا كان الـ workflow ينشر إصدارًا.
- فكّ ضغط الحزمة المحمولة على Windows 10/11 وشغّل `DZLiveStudio.exe`.

### 6) التحديث لاحقًا
1. احذف ملف `DZ-LIVE-STUDIO.zip` القديم أو استبدله بالنسخة الأحدث
   (نفس الاسم، في جذر المستودع).
2. ادفع التغيير (Commit). يبدأ بناء جديد تلقائيًا.
3. لا تعدّل ملف الـ workflow إلا إذا وصلتك نسخة محدّثة منه.

### إذا فشل البناء
- افتح التشغيل الفاشل في **Actions** واقرأ أول خطأ أحمر؛ سجلّات البناء
  موجودة أيضًا في `build/logs/` داخل الـ artifacts إن وُجدت.
- فشل تنزيل obs-studio وحده لا يُفشل البناء: تظهر تحذيرات وتخرج الحزمة
  بحالة «المحرّك غير متاح» حتى يوضع `obs.dll` بجانب البرنامج.

---

## English — exact steps

### 1) Create the repository
1. On GitHub, click **New repository**.
2. Name it e.g. `DZ-LIVE-STUDIO`; choose Private or Public.
3. Click **Create repository**. Do not add a README from GitHub (the ZIP
   already contains one).

### 2) Upload the ZIP as-is
1. In the repository, click **Add file** -> **Upload files**.
2. Drag `DZ-LIVE-STUDIO.zip` **as-is, without unzipping**, to the root.
3. Click **Commit changes**.

### 3) Create the workflow file
1. Click **Add file** -> **Create new file**.
2. Name it exactly `.github/workflows/dz-live-studio.yml`
   (typing the slashes creates the folders).
3. Paste the workflow text supplied with the delivery, unchanged.
4. Click **Commit changes**.

### 4) Run the build
- It runs automatically on push to the main branch, or manually from the
  **Actions** tab (**Run workflow**).
- A green check means build, tests, self-test, and packaging passed.

### 5) Download the result
- From the successful run page, **Artifacts** section: download
  `DZ-LIVE-STUDIO-<VERSION>-win64-portable.zip`.
- Or from **Releases** if the workflow publishes one.
- Unzip on Windows 10/11 and run `DZLiveStudio.exe`.

### 6) Updating later
1. Replace `DZ-LIVE-STUDIO.zip` at the repository root with the newer ZIP
   (same file name).
2. Commit/push. A new build starts automatically.
3. Leave the workflow file alone unless you receive an updated one.

### If the build fails
- Open the failed run in **Actions** and read the first red error; build
  logs are also under `build/logs/` in the artifacts when present.
- An obs-studio download failure alone does not fail the build: it warns
  and packages with the engine-unavailable state until `obs.dll` is placed
  next to the executable.

## What CI does (reference)

```text
windows-2022 runner
  -> extract DZ-LIVE-STUDIO.zip at repo root
  -> scripts/ci/build.ps1 -Stage deps    (pinned Qt + obs-studio)
  -> scripts/ci/build.ps1 -Stage build   (cmake, ctest, self-test, package)
  -> upload dist/ as artifact / release
```

All dependency versions are pinned in `scripts/ci/deps.lock.json`.
