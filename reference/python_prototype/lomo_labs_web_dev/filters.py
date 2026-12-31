import os
import random
import numpy as np
from PIL import Image, ImageFilter
from concurrent.futures import ProcessPoolExecutor, as_completed

# NOTE: UTILITIES GO BELOW HERE

def process_folder(photograph_folder, filter_recipe):
    if filter_type is None:
        print("Invalid filter selection. Exiting.")
        return

    output_folder = os.path.join(photograph_folder, "lomo_lab_prints")
    os.makedirs(output_folder, exist_ok=True)  # Create output folder upfront

    # Get a list of JPG files
    jpg_files = [f for f in os.listdir(photograph_folder) if f.endswith(".jpg")]

    if not jpg_files:
        print("No images to process. Exiting.")
        return

    # Use ProcessPoolExecutor for parallel processing

    with ProcessPoolExecutor() as executor:    #max processing speed full cpu power
    #with ProcessPoolExecutor(max_workers=4) as executor:
        futures = {
            executor.submit(
                process_single_file, filename, photograph_folder, output_folder, filter_type, soup_type, blend_strength
            ): filename
            for filename in jpg_files
        }

        # Track progress and handle results
        for future in as_completed(futures):
            filename = futures[future]
            try:
                if future.result():  # Check if the file was processed successfully
                    print(f"Processed: {filename}")
                else:
                    print(f"Failed to process: {filename}")
            except Exception as e:
                print(f"Error processing {filename}: {e}")

def process_single_file(filename, photograph_folder, output_folder, filter_type, soup_type, blend_strength):
    try:
        photograph_path = os.path.join(photograph_folder, filename)
        photograph = Image.open(photograph_path).convert("RGB")
        new_image = filter_type(photograph, soup_type, blend_strength)
        
        if new_image is not None:
            save_image(new_image, photograph_path, output_folder)
            return True  # Indicate successful processing
    except Exception as e:
        print(f"Error processing {filename}: {e}")
    return False  # Indicate failure

def save_image(img, original_path, output_folder):
    # Construct output path in the output folder with a modified filename
    output_path = os.path.join(output_folder, os.path.basename(original_path).replace(".jpg", "_lomo_labs.jpg"))
    img.save(output_path, "JPEG")
    print(f"New image saved as: {output_path}")


def blender(image, filter_recipe):

    img_rgba = image.convert("RGBA")
    img_array = np.array(img_rgba, dtype=np.float32)

    for ingredient in filter_recipe:

        if ingredient['filter_name'] == 'black_and_white':
            img_array = black_and_white(img_array, ingredient['fade_intensity'])

        elif ingredient['filter_name'] == 'expired_film':
            img_array = expired_film(img_array, img_rgba)

        elif ingredient['filter_name'] == 'flip_the_brownie':
            img_array = flip_the_brownie(img_array, img_rgba, ingredient['blur'])

        elif ingredient['filter_name'] == 'film_soup':
            img_array = film_soup(img_array, img_rgba, ingredient['soup'], ingredient['soak_time'])


# NOTE: FILTERS GO BELOW HERE

def black_and_white(img1_array, fade_intensity):

    # Convert the RGB image to grayscale and repeat to match RGB channels
    img2_array = np.dot(img1_array[..., :3], [0.299, 0.587, 0.114])[..., None]
    img2_array = np.repeat(img2_array, 3, axis=-1)  # Shape: (H, W, 3)

    blend_strength = int(fade_intensity) / 100

    # Perform blending
    blended_array = (1 - blend_strength) * img1_array + blend_strength * img2_array

    # Clip values and convert back to uint8
    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)

    return blended_array


def expired_film(img_array, img1_rgba):
    # Load a random wash layer
    wash_folder = "./graphic_stacks/Expired_film_flares/"
    wash_images = [f for f in os.listdir(wash_folder) if f.endswith('.png')]
    if not wash_images:
        print("No wash images found. Returning the original image.")
        return img_array

    random_wash_path = os.path.join(wash_folder, random.choice(wash_images))
    wash_img = Image.open(random_wash_path).convert("RGBA")  # Keep transparency in wash images

    # Resize wash layer to match photograph dimensions
    wash_img = wash_img.resize(img1_rgba.size, resample=Image.BILINEAR)

    # Convert images to NumPy arrays
    wash_array = np.array(wash_img, dtype=np.float32)

    # Extract alpha channel from the wash layer
    alpha = wash_array[:, :, 3] / 255.0  # Normalize to 0-1
    blend_intensity = 0.45  # Set blend intensity for the wash layer
    #blend_intensity = 0.15  # Set blend intensity for the wash layer

    # Perform blending operation
    blended_rgb = img_array[:, :, :3] * (1 - blend_intensity * alpha[:, :, None]) + \
                    wash_array[:, :, :3] * (blend_intensity * alpha[:, :, None])
    blended_rgb = blended_array.clip(0, 255).astype('uint8')  # Ensure valid pixel range

    # Preserve original image alpha channel
    blended_alpha = np.full(blended_rgb.shape[:2], 255, dtype=np.uint8)  # Make fully opaque

    # Randomly select two channels to modify
    channels = ['r', 'g', 'b']
    channel_indices = [0, 1, 2]  # Corresponds to r, g, b in NumPy arrays
    random.shuffle(channel_indices)
    channel_1, channel_2, channel_3 = channel_indices

    # Generate random reduce and enhance factors for pixel-level variability
    reduce_factors = np.random.uniform(0.4, 1.0, blended_rgb.shape[:2])
    enhance_factors_1 = np.random.uniform(1.0, 1.3, blended_rgb.shape[:2])
    enhance_factors_2 = np.random.uniform(1.0, 1.3, blended_rgb.shape[:2])

    # Apply pixel-level channel adjustments
    blended_rgb[:, :, channel_1] = (blended_rgb[:, :, channel_1] * reduce_factors).clip(0, 255).astype('uint8')
    blended_rgb[:, :, channel_2] = (blended_rgb[:, :, channel_2] * enhance_factors_1).clip(0, 255).astype('uint8')
    blended_rgb[:, :, channel_3] = (blended_rgb[:, :, channel_3] * enhance_factors_2).clip(0, 255).astype('uint8')

    # Combine RGB with Alpha
    blended_array = np.dstack((blended_rgb, blended_alpha))

    return blended_array


def flip_the_brownie(img_array, img_rgba, blur):
    # Create a blurred version of the image
    blurred_img = img_rgba.filter(ImageFilter.GaussianBlur(blur))
    blurred_array = np.array(blurred_img, dtype=np.float32)

    # Get image dimensions
    height, width = img_array.shape[:2]

    # Generate a distance map (normalized 0 to 1)
    y, x = np.ogrid[:height, :width]
    center_y, center_x = height / 2, width / 2
    distance_map = np.sqrt((x - center_x) ** 2 + (y - center_y) ** 2)

    # Define sharp center size
    center_radius = min(height, width) / 4  # Adjust for desired sharp center size
    max_distance = np.sqrt(center_x**2 + center_y**2)

    # Create a smooth transition from the sharp center to the blur
    falloff = np.clip((distance_map - center_radius) / (max_distance - center_radius), 0, 1) ** 2  # Quadratic smooth blend

    # Create the blending mask (1 = sharp, 0 = full blur)
    sharp_mask = (1 - falloff)[..., np.newaxis]  # Expand to (H, W, 1) for broadcasting

    # Blend images (RGB only)
    blended_array = img_array.copy()
    blended_array[..., :3] = img_array[..., :3] * sharp_mask + blurred_array[..., :3] * (1 - sharp_mask)

    # Clip and return the RGBA NumPy array
    return np.clip(blended_array, 0, 255).astype(np.uint8)




def load_soup_image(soup_type):
    # Randomly select a soup image from the chosen folder
    soup_folder = os.path.join("graphic_stacks/film_soups", soup_type)
    soup_images = [f for f in os.listdir(soup_folder) if f.endswith('.png')]
    if not soup_images:
        print(f"No images found in the '{soup_type}' folder.")
        return None

    random_soup_path = os.path.join(soup_folder, random.choice(soup_images))
    soup_image = Image.open(random_soup_path).convert("RGBA")
    return soup_image


def film_soup(img1_array, img_rgba, soup, blend_strength):

    # Load a new random soup image for each photograph
    img2 = load_soup_image(soup)
    if img2 is None:
        print("No soup images found. Returning the original image.")
        return img1_array  # Ensure we're returning an array

    # Resize the soup image to match the original image size
    img2_resized = img2.resize(img_rgba.size, Image.LANCZOS)

    # Convert images to NumPy arrays
    img2_array = np.array(img2_resized, dtype=np.float32)  # Shape: (H, W, 4)

    # Calculate brightness for img1 (normalized to 0-1)
    brightness = np.mean(img1_array[:, :, :3], axis=2) / 255.0  # Shape: (H, W)

    # Darkness weight to influence how much darker pixels should be affected
    darkness_weight = 1.25

    # Adjust brightness based on darkness_weight
    adjusted_brightness = brightness ** darkness_weight  # Shape: (H, W)

    # Adjust blend strength based on brightness
    adjusted_dominance = blend_strength * adjusted_brightness  # Shape: (H, W)

    # Add a dimension to adjusted_dominance to match RGB dimensions for broadcasting
    adjusted_dominance = np.expand_dims(adjusted_dominance, axis=2)  # Shape: (H, W, 1)

    # Perform blending (RGB only, leaving alpha untouched)
    blended_array = img1_array[:, :, :3] * (1 - adjusted_dominance) + img2_array[:, :, :3] * adjusted_dominance

    # Clip values to ensure they stay within the valid range [0, 255]
    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)

    # Keep the original alpha channel from img1_array
    final_array = np.dstack((blended_array, img1_array[:, :, 3]))

    return final_array  # Ensures an RGBA array is returned




if __name__ == "__main__":
    main()

