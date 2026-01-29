#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/atomic.h>


/// Module pour lire un encodeur quadrature avec décodage x4 ///


// Définitions
#define GPIO_A 517 // GPIO 5
#define GPIO_B 518 // GPIO 6
#define CPR 840 // Counts Per Revolution
#define DEVICE_NAME "gpio_counter_reel_nv"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Fatah");
MODULE_DESCRIPTION("Quadrature Encoder Driver (x4 decoding)");
MODULE_VERSION("2.0");

// Variables globales
static int irqA, irqB; // Numéros IRQ
static struct kobject *enc_kobj; // kobject sysfs

// Compteur et état précédent
static atomic_long_t counter = ATOMIC_LONG_INIT(0); 
static atomic_t prev_state = ATOMIC_INIT(0);

// Table de décodage quadrature (x4)
static const int8_t quad_table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

// Lire l'état actuel des signaux A et B
static inline uint8_t read_state(void)
{
    int A = gpio_get_value(GPIO_A);
    int B = gpio_get_value(GPIO_B);
    return (A << 1) | B;
}

// Gestionnaire d'interruption
static irqreturn_t encoder_irq_handler(int irq, void *dev_id)
{   
    // Lire l'état actuel et précédent
    uint8_t state = read_state();
    uint8_t old = atomic_read(&prev_state);

    // Calculer l'index dans la table de décodage
    uint8_t index = (old << 2) | state; // 4 états précédents * 4 états actuels
    int8_t step = quad_table[index];

    if (step) {
        long val = atomic_long_add_return(step, &counter); // Mise à jour atomique du compteur

        if (val > CPR || val < -CPR) // Si le compteur dépasse CPR ou -CPR
            atomic_long_set(&counter, 0);
    }

    atomic_set(&prev_state, state);
    return IRQ_HANDLED;
}



// Fonctions sysfs pour afficher et modifier le compteur
static ssize_t count_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%ld\n", atomic_long_read(&counter));
}

// Afficher l'angle en millidegrés
static ssize_t angle_show(struct kobject *kobj,struct kobj_attribute *attr,char *buf)
{
    long cnt = atomic_long_read(&counter);
    long angle_mdeg = cnt * 360000 / CPR; // Convertir en millidegrés
    return sprintf(buf, "%ld.%03ld\n", angle_mdeg / 1000, angle_mdeg % 1000);
}


// Modifier le compteur
static ssize_t count_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    long val;
    if (kstrtol(buf, 10, &val) < 0) // Conversion de chaîne en long
        return -EINVAL; // Valeur invalide

    atomic_long_set(&counter, val); // Mettre à jour le compteur
    return count;
}

/// Attributs sysfs ///
static struct kobj_attribute count_attr =
    __ATTR(count, 0664, count_show, count_store);

static struct kobj_attribute angle_attr =
    __ATTR(angle, 0444, angle_show, NULL);



// Initialisation du module
static int __init encoder_init(void)
{
    int ret; // Code de retour

    pr_info("gpio_counter_reel_nv: init\n");

    ///// Demander les GPIO /////
    ret = gpio_request(GPIO_A, DEVICE_NAME);
    if (ret) return ret;

    ret = gpio_request(GPIO_B, DEVICE_NAME);
    if (ret) {
        gpio_free(GPIO_A);
        return ret;
    }

    /// Configurer les GPIO en entrée /////
    gpio_direction_input(GPIO_A);
    gpio_direction_input(GPIO_B);

    atomic_set(&prev_state, read_state());

    /// Demander les IRQ /////
    irqA = gpio_to_irq(GPIO_A);
    irqB = gpio_to_irq(GPIO_B);

    /// Demander les interruptions /////
    ret = request_irq(irqA, encoder_irq_handler,IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, DEVICE_NAME, NULL);
    if (ret) goto err;

    ret = request_irq(irqB, encoder_irq_handler,IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,DEVICE_NAME, NULL);


    if (ret) {
        free_irq(irqA, NULL);
        goto err;
    }

    // Créer le kobject sysfs
    enc_kobj = kobject_create_and_add(DEVICE_NAME, kernel_kobj);
    if (!enc_kobj) {
        free_irq(irqA, NULL);
        free_irq(irqB, NULL);
        goto err;
    }


    /// Créer les fichiers sysfs /////
    // à trouver dans : /sys/kernel/gpio_counter_reel_nv/count
    // et /sys/kernel/gpio_counter_reel_nv/angle
    ret = sysfs_create_file(enc_kobj, &count_attr.attr);
    if (ret) goto err_sysfs;
    ret = sysfs_create_file(enc_kobj, &angle_attr.attr);
    if (ret) goto err_sysfs;

    pr_info("gpio_counter_reel_nv: loaded (x4 decoding)\n");
    return 0;
    

/// Gestion des erreurs ///
err_sysfs:
    kobject_put(enc_kobj);
    free_irq(irqA, NULL);
    free_irq(irqB, NULL);
    gpio_free(GPIO_A);
    gpio_free(GPIO_B);
    return ret;

err:
    gpio_free(GPIO_A);
    gpio_free(GPIO_B);
    return -EINVAL;
}




// Nettoyage du module
static void __exit encoder_exit(void)
{
    sysfs_remove_file(enc_kobj, &count_attr.attr);
    sysfs_remove_file(enc_kobj, &angle_attr.attr);
    kobject_put(enc_kobj);

    free_irq(irqA, NULL);
    free_irq(irqB, NULL);

    gpio_free(GPIO_A);
    gpio_free(GPIO_B);

    pr_info("gpio_counter_reel_nv: unloaded (count=%ld)\n",
            atomic_long_read(&counter));
}


// Macros d'initialisation et de nettoyage du module
module_init(encoder_init);
module_exit(encoder_exit);


/*
make
sudo insmod gpio_counter_reel_nv.ko
watch -n 0.001 cat /sys/kernel/gpio_counter_reel_nv/count
watch -n 0.001 cat /sys/kernel/gpio_counter_reel_nv/angle

echo 0 | sudo tee /sys/kernel/gpio_counter_reel_nv/count

*/
