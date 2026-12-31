import os
import random
from PIL import Image

def get_user_inputs():
    # Get the folder to process
    photograph_folder = input("Enter the path to your folder of photographs (JPG): ")
    return photograph_folder

def process_folder(photograph_folder):
    output_folder = os.path.join(photograph_folder, "film_soup_results")
    os.makedirs(output_folder, exist_ok=True)

    # Process each JPG file in the folder
    for filename in os.listdir(photograph_folder):
        if filename.endswith(".jpg"):
            photograph_path = os.path.join(photograph_folder, filename)
            try:
                # Load the photograph
                photograph = Image.open(photograph_path).convert("RGB")
                
                # Apply the expired film filter
                blended_img = expire_film_filter(photograph)
                
                # Save the result
                save_image(blended_img, filename, output_folder)
            except IOError:
                print(f"Error: Could not open {photograph_path}.")

def expire_film_filter(img):
    # Load a random wash layer
    wash_folder = "./graphic_stacks/Expired_film_flares/"  # Update this path as needed
    wash_images = [f for f in os.listdir(wash_folder) if f.endswith('.png')]
    if not wash_images:
        print("No wash images found.")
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

def save_image(img, filename, output_folder, suffix="_expired_film"):
    # Create the output path with a suffix
    output_path = os.path.join(output_folder, filename.replace(".jpg", f"{suffix}.jpg"))
    img.save(output_path, "JPEG")
    print(f"Image saved as: {output_path}")

def main():
    photograph_folder = get_user_inputs()
    if not photograph_folder:
        return

    # Process the entire folder
    process_folder(photograph_folder)

if __name__ == "__main__":
    main()

