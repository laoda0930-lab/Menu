# GitHub 上传清单

## 上传前检查

- [ ] `cmake --build --preset Debug` 构建通过
- [ ] `build/` 和 `tmp/` 没有被加入 Git
- [ ] README 中的引脚说明与实际接线一致
- [ ] 确认是否公开上传硬件资料 PDF/JPG
- [ ] 确认是否添加开源许可证

## 建议的首次提交流程

如果当前目录还不是 Git 仓库：

```powershell
git init
git branch -M main
git add .
git status
git commit -m "feat: add STM32 ST7735 menu firmware"
```

创建 GitHub 空仓库后：

```powershell
git remote add origin https://github.com/<your-name>/<repo-name>.git
git push -u origin main
```

## 建议不要提交

- `build/`
- `tmp/`
- `*.elf`
- `*.hex`
- `*.bin`
- `*.map`
- 本地临时日志和备份文件

## 推荐仓库描述

```text
STM32F103 ST7735 TFT menu firmware with rotary encoder, Chinese UI, PWM backlight, buzzer, and RGB LED tests.
```

## 推荐主题标签

```text
stm32
stm32f103
st7735
embedded
cmake
rotary-encoder
tft-display
```
