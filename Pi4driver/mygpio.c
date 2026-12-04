#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/gpio/consumer.h>
#include <linux/of_gpio.h>
#include <linux/interrupt.h>
#include <linux/atomic.h> 

#define DRIVER_NAME "mygpio" // Must start with "my"
#define DEVICE_NAME "but0"   // Name of specific device

static dev_t dev_num;
static struct cdev mygpio_cdev;
static struct class *mygpio_class;
static struct gpio_desc *gpio_btn0;
static struct gpio_desc *gpio_btn1;
static struct gpio_desc *gpio_btn2;
static struct gpio_desc *gpio_btn3;
static struct gpio_desc *gpio_btn4;
static struct gpio_desc *gpio_btn5;
static struct gpio_desc *gpio_led0;
static struct gpio_desc *gpio_led1;
static struct gpio_desc *gpio_led2;
//static int flag;
static unsigned long pending_buttons;
int buttons[6] = {0, 1, 2, 3, 4, 5};


DECLARE_WAIT_QUEUE_HEAD(wq);

irqreturn_t my_isr(int, void *but_id) {
    int button_minor = *(int *)but_id;
    printk(KERN_ALERT "In ISR. Button pressed:  %d\n", button_minor);
    set_bit(button_minor, &pending_buttons);
    //flag = 1;
    wake_up(&wq); // Signal!!!
    


    
    return IRQ_HANDLED;

}

static ssize_t mygpio_read(struct file *file, char __user *buf, size_t len, loff_t *off)
{
    char kbuf[16]; // Buffer allocated in kernel
    int value = 0; // Value to be read from GPIO
    //wait_event_interruptible(wq, flag==1); // Wait until woken up...	
    //flag = 0; // Reset flag
    // If flag == 1 then continue...
    // Set value
    //value = 23;
    //int gpiod_get_value(const struct gpio_desc *desc)

    int minor = iminor(file->f_inode);

    if (minor >= 0 && minor < 6) {
    int ret = wait_event_interruptible(
        wq, test_bit(minor, &pending_buttons));
    if (ret)
        return ret;

    test_and_clear_bit(minor, &pending_buttons);
}
    switch(minor) {
    case 0: // minor number 0
        
        value = gpiod_get_value(gpio_btn0);
        break;
    case 1: // minor number 1
        value = gpiod_get_value(gpio_btn1);
        break;
    case 2: // minor number 2
        value = gpiod_get_value(gpio_btn2);
        break;
    case 3: // minor number 3
        value = gpiod_get_value(gpio_btn3);
        break;
    case 4: // minor number 4
        value = gpiod_get_value(gpio_btn4);
        break;
    case 5: // minor number 5
        value = gpiod_get_value(gpio_btn5);
        break;
    case 6: // minor number 6
        value = gpiod_get_value(gpio_led0);
        break;
    case 7: // minor number 7
        value = gpiod_get_value(gpio_led1);
        break;
    case 8: // minor number 8
        value = gpiod_get_value(gpio_led2);
        break;
    default:
        break;
    }


    // Format string
    int n = snprintf(kbuf, sizeof(kbuf), "%i\n", value);

    // Copy string to user space
    if (copy_to_user(buf, kbuf, ++n))
        return -EFAULT;
        
    *off += n; // make cat run infinite loop
    return n; // Return length of string
    

}

static ssize_t mygpio_write(struct file *file, const char __user *buf, size_t len, loff_t *off)
{
    char kbuf[16];
    int value;
    

    // Return error if data written is bigger than kernel buffer
    if (len >= sizeof(kbuf))
        return -EINVAL;

    // Copy data from user space to kernel space
    if (copy_from_user(kbuf, buf, len))
        return -EFAULT;

    // Append a zero-termination to ascii buffer (C-string)
    kbuf[len] = '\0';

    // Convert string to int value (aut base)
    if (kstrtoint(kbuf, 0, &value))
        return -EINVAL;
    int minor = iminor(file->f_inode);
    switch(minor) {
    case 0: // minor number 0
        break;
    case 1: // minor number 1
        break;
    case 6: //LED
        gpiod_set_value(gpio_led0, value);
        break;
    case 7: // LED
        gpiod_set_value(gpio_led1, value);
        break;
    case 8: // LED
        gpiod_set_value(gpio_led2, value);
        break;
    default:
        break;
    // Use value for something...
    }
    printk(KERN_INFO "Recieved %d from user_space\n", value);

    // Return that written length = requested write length => Everything ok
    return len;
}

// Define which file functions to use for file operations
static struct file_operations mygpio_fops = {
    .owner = THIS_MODULE,
    .read  = mygpio_read,
    .write = mygpio_write,
};

static int mygpio_probe(struct platform_device *pdev)
{
     // Activity 3.2: Allocate GPIO descriptors from Device tree entry
    //gpio_btn = gpiod_get_index(dev, <device tree -gpios prefix >, <device tree gpios index>, <Flag from gpiod_flags (in/out etc.)>);

    int err = 0;
    struct device *dev = &pdev->dev;
    gpio_btn0 = gpiod_get_index(dev, "my", 0, GPIOD_IN); // 0 is the index in GPIO Tree file mygpio-dt.dts!!!
    gpio_btn1 = gpiod_get_index(dev, "my", 1, GPIOD_IN); // 1 is the index in GPIO Tree file mygpio-dt.dts!!!
    gpio_btn2 = gpiod_get_index(dev, "my", 2, GPIOD_IN); // 2 is the index in GPIO Tree file mygpio-dt.dts!!!
    gpio_btn3 = gpiod_get_index(dev, "my", 3, GPIOD_IN); // 3 is the index in GPIO Tree file mygpio-dt.dts!!!
    gpio_btn4 = gpiod_get_index(dev, "my", 4, GPIOD_IN); // 4 is the index in GPIO Tree file mygpio-dt.dts!!!
    gpio_btn5 = gpiod_get_index(dev, "my", 5, GPIOD_IN); // 5 is the index in GPIO Tree file mygpio-dt.dts!!!

    gpio_led0 = gpiod_get_index(dev, "my", 6, GPIOD_OUT_LOW); // LED is index 7
    gpio_led1 = gpiod_get_index(dev, "my", 7, GPIOD_OUT_LOW); // LED is index 7
    gpio_led2 = gpiod_get_index(dev, "my", 8, GPIOD_OUT_LOW); // LED is index 7
    // Activity 3.2: Check that gpio_btn is non-zero
    for (int i = 0; i < 6; i++) {
        if (IS_ERR(gpiod_get_index(dev, "my", i, GPIOD_IN))) {
            err = PTR_ERR(gpiod_get_index(dev, "my", i, GPIOD_IN));
            dev_err(dev, "Failed to get GPIO descriptor for button %d: %d\n", i, err);
            return err;
        }
    }
    for (int i = 6; i < 9; i++) {
        if (IS_ERR(gpiod_get_index(dev, "my", i, GPIOD_OUT_LOW))) {
            err = PTR_ERR(gpiod_get_index(dev, "my", i, GPIOD_OUT_LOW));
            dev_err(dev, "Failed to get GPIO descriptor for LED %d: %d\n", i - 6, err);
            return err;
        }
    }

    return err;
}

static void mygpio_remove(struct platform_device *pdev)
{
    // Activity 3.2: Cleanup what was allocated in Probe
    gpiod_put(gpio_btn0);
    gpiod_put(gpio_btn1);
    gpiod_put(gpio_btn2);
    gpiod_put(gpio_btn3);
    gpiod_put(gpio_btn4);
    gpiod_put(gpio_btn5);
    gpiod_put(gpio_led0);
    gpiod_put(gpio_led1);
    gpiod_put(gpio_led2);
}

static const struct of_device_id of_mygpio_platform_device_match[] = {
   { .compatible = "au-ece,my-gpio,mygpio", }, {},
 };

 static struct platform_driver mygpio_platform_driver = {
 	.probe      = mygpio_probe,
 	.remove	    = mygpio_remove,
 	.driver     = {
    .name   = "mygpio",
 		.of_match_table = of_mygpio_platform_device_match,
 		.owner = THIS_MODULE,
 	},
 };

/* 
    mygpio init
    This is boiler-plate code for a character driver.
    It allocates an available Major number and uses
    only one Minor number, 0.
    Creates a class and one device for minor number 0
*/
static int mygpio_init(void)
{
    int ret;
    

    // Request an available Major number and Minor numbers [0..255]
    ret = alloc_chrdev_region(&dev_num, 0, 255, DRIVER_NAME);
    if (ret)
        return ret;

    // Initialize character driver with the fileoperations in mygpio_fops and add the driver to Linux's list of drivers 
    cdev_init(&mygpio_cdev, &mygpio_fops);
    ret = cdev_add(&mygpio_cdev, dev_num, 255);
    if (ret)
        goto unregister_region;

    // Create a class in /sys/class (needed for devices)
    mygpio_class = class_create(DRIVER_NAME);
    if (IS_ERR(mygpio_class)) {
        ret = PTR_ERR(mygpio_class);
        goto del_cdev;
    }

    // Create a device: 
    // Major = the one allocated with `alloc_chrdev_region`
    // Minor = 0
    // Name = <DRIVER_NAME>-<DEVICE_NAME> eg /dev/mygpio-but0

    // buttons
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(0)), NULL, "%s-%s", DRIVER_NAME, "but0");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(1)), NULL, "%s-%s", DRIVER_NAME, "but1");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(2)), NULL, "%s-%s", DRIVER_NAME, "but2");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(3)), NULL, "%s-%s", DRIVER_NAME, "but3");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(4)), NULL, "%s-%s", DRIVER_NAME, "but4");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(5)), NULL, "%s-%s", DRIVER_NAME, "but5");
    
    // LEDS
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(6)), NULL, "%s-%s", DRIVER_NAME, "led0");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(7)), NULL, "%s-%s", DRIVER_NAME, "led1");
    device_create(mygpio_class, NULL, MKDEV(MAJOR(dev_num), MINOR(8)), NULL, "%s-%s", DRIVER_NAME, "led2");


    // Register driver as a Platform driver
    // (Driver for on-board devices described in a device tree)
    ret = platform_driver_register(&mygpio_platform_driver);
    if(ret)
        goto cleanup_device;

    printk(KERN_INFO "%s: loaded (major=%d)\n", DRIVER_NAME, MAJOR(dev_num));
    ret = request_irq(gpiod_to_irq(gpio_btn0), my_isr, IRQF_TRIGGER_FALLING,
                 "mygpio IRQ", &buttons[0]);
    ret = request_irq(gpiod_to_irq(gpio_btn1), my_isr, IRQF_TRIGGER_FALLING,
    "mygpio IRQ", &buttons[1]);
    ret = request_irq(gpiod_to_irq(gpio_btn2), my_isr, IRQF_TRIGGER_FALLING,
    "mygpio IRQ", &buttons[2]);
    ret = request_irq(gpiod_to_irq(gpio_btn3), my_isr, IRQF_TRIGGER_FALLING,
    "mygpio IRQ", &buttons[3]);
    ret = request_irq(gpiod_to_irq(gpio_btn4), my_isr, IRQF_TRIGGER_FALLING,
    "mygpio IRQ", &buttons[4]);
    ret = request_irq(gpiod_to_irq(gpio_btn5), my_isr, IRQF_TRIGGER_FALLING,
    "mygpio IRQ", &buttons[5]);
    return ret;

cleanup_device:    
    device_destroy(mygpio_class, dev_num);
    class_destroy(mygpio_class);
del_cdev:
    cdev_del(&mygpio_cdev);
unregister_region:
    unregister_chrdev_region(dev_num, 255);
    return ret;

    
}

static void mygpio_exit(void)
{
    // Exit cleanup is reverse-order from init!!!
    free_irq(gpiod_to_irq(gpio_btn0), &buttons[0]);
    free_irq(gpiod_to_irq(gpio_btn1), &buttons[1]);
    free_irq(gpiod_to_irq(gpio_btn2), &buttons[2]);
    free_irq(gpiod_to_irq(gpio_btn3), &buttons[3]);
    free_irq(gpiod_to_irq(gpio_btn4), &buttons[4]);
    free_irq(gpiod_to_irq(gpio_btn5), &buttons[5]);

    platform_driver_unregister(&mygpio_platform_driver);
    device_destroy(mygpio_class, dev_num);
    device_destroy(mygpio_class, dev_num+1);
    device_destroy(mygpio_class, dev_num+2);
    device_destroy(mygpio_class, dev_num+3);
    device_destroy(mygpio_class, dev_num+4);
    device_destroy(mygpio_class, dev_num+5);
    device_destroy(mygpio_class, dev_num+6);
    device_destroy(mygpio_class, dev_num+7);
    device_destroy(mygpio_class, dev_num+8);


    class_destroy(mygpio_class);
    cdev_del(&mygpio_cdev);
    unregister_chrdev_region(dev_num, 255);
    printk(KERN_INFO "%s: unloaded\n", DRIVER_NAME);
    
}

module_init(mygpio_init);
module_exit(mygpio_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Peter HM <phm@ece.au.dk>");
MODULE_DESCRIPTION("Minimal GPIO char driver");