import os
import random
from PIL import Image

# WARN: --------------------- UTILS BELOW ----------------------------

def process_folder(photograph_folder, filter_type, soup_type, blend_strength):
    if filter_type is None:
        print("Invalid filter selection. Exiting.")
        return

    output_folder = os.path.join(photograph_folder, "lomo_labs")
    processed_any = False  # Track if any images are processed

    # Process each JPG file in the folder
    for filename in os.listdir(photograph_folder):
        if filename.endswith(".jpg"):
            photograph_path = os.path.join(photograph_folder, filename)
            try:
                # Load the photograph
                photograph = Image.open(photograph_path).convert("RGB")

                # Apply the filter
                new_image = filter_type(photograph, soup_type, blend_strength)

                # Save the result
                if new_image is not None:  # Ensure an image was returned
                    if not processed_any:
                        os.makedirs(output_folder, exist_ok=True)  # Create output folder when needed
                        processed_any = True
                    save_image(new_image, photograph_path, output_folder)
            except IOError:
                print(f"Error: Could not open {photograph_path}.")

    if not processed_any:
        print("No images processed. Output folder not created.")

def resize_to_match(img1, img2):
    width, height = img1.size
    return img1, img2.resize((width, height), resample=Image.BILINEAR)

def save_image(img, original_path, output_folder):
    # Construct output path in the output folder with a modified filename
    output_path = os.path.join(output_folder, os.path.basename(original_path).replace(".jpg", "_filmsoup.jpg"))
    img.save(output_path, "JPEG")
    print(f"Film soup image saved as: {output_path}")

# WARN: --------------------- FILTERS BELOW ----------------------------

def expire_film_filter(img, soup_type=None, blend_strength=None):
    # Load a random wash layer
    wash_folder = "./graphic_stacks/Expired_film_flares/"
    wash_images = [f for f in os.listdir(wash_folder) if f.endswith('.png')]
    if not wash_images:
        print("No wash images found. Returning the original image.")
        return img

    random_wash_path = os.path.join(wash_folder, random.choice(wash_images))
    wash_img = Image.open(random_wash_path).convert("RGBA")  # Keep transparency in wash images

    # Create a copy of the original image
    new_expired_img = img.copy().convert("RGBA")

    # Resize wash layer to match photograph dimensions
    wash_img = wash_img.resize(img.size, resample=Image.BILINEAR)

    # Set blend intensity for the wash layer (50% impact)
    blend_intensity = 0.5

    # Randomly select two channels to modify
    channels = ['r', 'g', 'b']
    channel_1, channel_2, channel_3 = random.sample(channels, 3)

    # Blend the images, considering transparency in the wash image
    for x in range(img.width):
        for y in range(img.height):
            base_r, base_g, base_b = img.getpixel((x, y))
            wash_r, wash_g, wash_b, wash_a = wash_img.getpixel((x, y))

            # Calculate the blended color with reduced wash impact
            r = int((base_r * (1 - blend_intensity * (wash_a / 255)) + wash_r * blend_intensity * (wash_a / 255)))
            g = int((base_g * (1 - blend_intensity * (wash_a / 255)) + wash_g * blend_intensity * (wash_a / 255)))
            b = int((base_b * (1 - blend_intensity * (wash_a / 255)) + wash_b * blend_intensity * (wash_a / 255)))

            # Adjust channels randomly
            reduce_factor = random.uniform(0.5, 1.0)  # Reduce factor
            enhance_factor_1 = random.uniform(1.0, 1.3)  # Enhance factor
            enhance_factor_2 = random.uniform(1.0, 1.3)  # Enhance factor

            if channel_1 == 'r':
                r = int(r * reduce_factor)
            elif channel_1 == 'g':
                g = int(g * reduce_factor)
            elif channel_1 == 'b':
                b = int(b * reduce_factor)

            if channel_2 == 'r':
                r = int(min(r * enhance_factor_1, 255))
            elif channel_2 == 'g':
                g = int(min(g * enhance_factor_1, 255))
            elif channel_2 == 'b':
                b = int(min(b * enhance_factor_1, 255))

            if channel_3 == 'r':
                r = int(min(r * enhance_factor_2, 255))
            elif channel_3 == 'g':
                g = int(min(g * enhance_factor_2, 255))
            elif channel_3 == 'b':
                b = int(min(b * enhance_factor_2, 255))

            new_expired_img.putpixel((x, y), (r, g, b, 255))  # Set alpha to 255 for RGB conversion

    return new_expired_img.convert("RGB")  # Convert back to RGB if needed

def film_soup_filter(img1, soup_type, blend_strength):
    # Load a new random soup image for each photograph
    img2 = load_soup_image(soup_type)
    if img2 is None:
        print("No soup images found. Returning the original image.")
        return img1

    img1, img2 = resize_to_match(img1, img2)

    # Blend each pixel based on user dominance factor and pixel brightness
    new_image = Image.new('RGB', img1.size)
    for x in range(img1.width):
        for y in range(img1.height):
            r1, g1, b1 = img1.getpixel((x, y))
            r2, g2, b2 = img2.getpixel((x, y))

            # Calculate brightness of the original pixel (img1)
            brightness = (r1 + g1 + b1) / 3 / 255  # Normalize to 0-1

            # Calculate adjusted dominance factor based on brightness
            adjusted_dominance = blend_strength * brightness

            # Blend colors using the adjusted dominance factor
            r = int(r1 * (1 - adjusted_dominance) + r2 * adjusted_dominance)
            g = int(g1 * (1 - adjusted_dominance) + g2 * adjusted_dominance)
            b = int(b1 * (1 - adjusted_dominance) + b2 * adjusted_dominance)

            new_image.putpixel((x, y), (r, g, b))

    return new_image

def load_soup_image(soup_type):
    # Randomly select a soup image from the chosen folder
    soup_folder = os.path.join("graphic_stacks/film_soups", soup_type)
    soup_images = [f for f in os.listdir(soup_folder) if f.endswith('.png')]
    if not soup_images:
        print(f"No images found in the '{soup_type}' folder.")
        return None

    random_soup_path = os.path.join(soup_folder, random.choice(soup_images))
    soup_image = Image.open(random_soup_path).convert("RGB")
    return soup_image

# WARN: --------------------- UI / MAIN BELOW ----------------------------

def main():
    photograph_folder = input("Enter the path to your folder of photographs (JPG): ")
    if not photograph_folder.strip():
        print("Error: Photograph folder path is empty.")
        return

    filter_selection = input("Select a filter: \n 1, Expired Film \n 2, Film Soup \n").strip()

    # Default values
    filter_type = None
    soup_type = None
    blend_strength = None

    if filter_selection == "1":
        filter_type = expire_film_filter
    elif filter_selection == "2":
        filter_type = film_soup_filter
        # Get the type of soup
        soups = ["beer", "gin", "rose", "rum", "whiskey"]
        soup_type = input(f"Choose a soup ({', '.join(soups)}): ").strip().lower()
        if soup_type not in soups:
            print("Invalid soup type. Exiting.")
            return

        # Get blend strength
        blend_strength_input = input("How much should the film soak up? (0-100): ").strip()
        if not blend_strength_input:
            print("No blend strength entered. Defaulting to 100.")
            blend_strength = 1.0  # Default to maximum blend
        else:
            try:
                blend_strength = int(blend_strength_input) / 100
            except ValueError:
                print("Invalid blend strength. Exiting.")
                return
    else:
        print("Invalid filter selection. Exiting.")
        return

    # Process the folder with the selected filter
    process_folder(photograph_folder, filter_type, soup_type, blend_strength)


if __name__ == "__main__":
    main()

