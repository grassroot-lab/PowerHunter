import hid

VID = 0x2E3C
PID = 0x5745

print("=== all HID devices ===")
for d in hid.enumerate():
    print(d)

print("\n=== PowerHunter (0x2E3C:0x5745) ===")
found = False
for d in hid.enumerate():
    if d.get("vendor_id") == VID and d.get("product_id") == PID:
        found = True
        print("product:", d.get("product_string"))
        print("manufacturer:", d.get("manufacturer_string"))
        print("usage_page:", hex(d.get("usage_page") or 0))
        print("usage:", hex(d.get("usage") or 0))
        print("input_report_length:", d.get("input_report_length"))
        print("output_report_length:", d.get("output_report_length"))
        print("path:", d.get("path"))

if not found:
    print("device not found, plug in USB and retry")
