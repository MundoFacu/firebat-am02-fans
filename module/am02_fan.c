// SPDX-License-Identifier: GPL-2.0-only
/*
 * am02_fan - ventiladores de la Firebat AM02 (placa ARB19L-F, EC 2.2) en hwmon.
 *
 * Solo lectura. Lee la memoria del EC en la pagina 0xFE0B0000, la misma que usa la
 * DSDT, por el mapeo compartido del driver ACPI. Direcciones ubicadas comparando
 * volcados en reposo y con carga (24/12/2026); ver ../README.md.
 */
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/err.h>
#include <linux/hwmon.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#define DRVNAME		"am02_fan"

#define EC_PAGE		0xFE0B0000
#define EC_PAGE_LEN	0x1000

#define EC_FAN1_DUTY	0x295	/* % */
#define EC_FAN1_RPM	0x298	/* byte alto; el bajo es el siguiente */
#define EC_FAN2_DUTY	0x2B5	/* %; este ventilador no informa vueltas */
#define EC_CPU_TEMP	0x470

static umode_t am02_is_visible(const void *data, enum hwmon_sensor_types type,
			       u32 attr, int channel)
{
	return 0444;
}

static int am02_read_rpm(void __iomem *ec, long *val)
{
	u8 hi, lo, again;
	int tries;

	/* El EC escribe los dos bytes por separado: releer el alto. */
	hi = readb(ec + EC_FAN1_RPM);
	for (tries = 0; tries < 3; tries++) {
		lo = readb(ec + EC_FAN1_RPM + 1);
		again = readb(ec + EC_FAN1_RPM);
		if (again == hi) {
			*val = hi << 8 | lo;
			return 0;
		}
		hi = again;
	}
	return -EAGAIN;
}

static int am02_read(struct device *dev, enum hwmon_sensor_types type,
		     u32 attr, int channel, long *val)
{
	void __iomem *ec = dev_get_drvdata(dev);
	u8 duty;

	switch (type) {
	case hwmon_fan:
		return am02_read_rpm(ec, val);
	case hwmon_pwm:
		duty = readb(ec + (channel ? EC_FAN2_DUTY : EC_FAN1_DUTY));
		*val = DIV_ROUND_CLOSEST(min_t(int, duty, 100) * 255, 100);
		return 0;
	case hwmon_temp:
		*val = readb(ec + EC_CPU_TEMP) * 1000L;
		return 0;
	default:
		return -EOPNOTSUPP;
	}
}

static int am02_read_string(struct device *dev, enum hwmon_sensor_types type,
			    u32 attr, int channel, const char **str)
{
	if (type != hwmon_temp)
		return -EOPNOTSUPP;
	*str = "CPU (EC)";
	return 0;
}

static const struct hwmon_ops am02_ops = {
	.is_visible = am02_is_visible,
	.read = am02_read,
	.read_string = am02_read_string,
};

static const struct hwmon_channel_info * const am02_info[] = {
	HWMON_CHANNEL_INFO(fan, HWMON_F_INPUT),
	HWMON_CHANNEL_INFO(pwm, HWMON_PWM_INPUT, HWMON_PWM_INPUT),
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT | HWMON_T_LABEL),
	NULL
};

static const struct hwmon_chip_info am02_chip_info = {
	.ops = &am02_ops,
	.info = am02_info,
};

static void am02_unmap(void *ec)
{
	acpi_os_unmap_iomem((void __iomem *)ec, EC_PAGE_LEN);
}

static int am02_probe(struct platform_device *pdev)
{
	struct device *hwmon;
	void __iomem *ec;
	int ret;

	ec = acpi_os_map_iomem(EC_PAGE, EC_PAGE_LEN);
	if (!ec)
		return -ENOMEM;
	ret = devm_add_action_or_reset(&pdev->dev, am02_unmap, (void __force *)ec);
	if (ret)
		return ret;

	hwmon = devm_hwmon_device_register_with_info(&pdev->dev, DRVNAME,
						     (void __force *)ec,
						     &am02_chip_info, NULL);
	return PTR_ERR_OR_ZERO(hwmon);
}

static struct platform_driver am02_driver = {
	.driver.name = DRVNAME,
	.probe = am02_probe,
};

/* El mapa depende del firmware: solo esta placa con este EC, sin forzar. */
static const struct dmi_system_id am02_dmi[] = {
	{
		.matches = {
			DMI_EXACT_MATCH(DMI_BOARD_VENDOR, "Firebat Computer"),
			DMI_EXACT_MATCH(DMI_BOARD_NAME, "ARB19L-F"),
			DMI_EXACT_MATCH(DMI_EC_FIRMWARE_RELEASE, "2.2"),
		},
	},
	{ }
};
MODULE_DEVICE_TABLE(dmi, am02_dmi);

static struct platform_device *am02_pdev;

static int __init am02_init(void)
{
	int ret;

	if (!dmi_check_system(am02_dmi))
		return -ENODEV;

	ret = platform_driver_register(&am02_driver);
	if (ret)
		return ret;

	am02_pdev = platform_device_register_simple(DRVNAME, PLATFORM_DEVID_NONE,
						    NULL, 0);
	if (IS_ERR(am02_pdev)) {
		platform_driver_unregister(&am02_driver);
		return PTR_ERR(am02_pdev);
	}
	return 0;
}

static void __exit am02_exit(void)
{
	platform_device_unregister(am02_pdev);
	platform_driver_unregister(&am02_driver);
}

module_init(am02_init);
module_exit(am02_exit);

MODULE_DESCRIPTION("Ventiladores Firebat AM02 (solo lectura)");
MODULE_LICENSE("GPL");
