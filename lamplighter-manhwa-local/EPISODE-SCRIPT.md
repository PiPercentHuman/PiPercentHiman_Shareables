# The Lamplighter Who Stole the Night: episode 1 script

An original story, drawn panel by panel with Qwen-Image-Edit-2511 in ComfyUI (see README.md).

## The recap narration

So here's the first episode. In the city of Veyra, the lamps never go out, and every one of them burns an hour of somebody's sleep. Nobody minds. Nobody even notices. Mira lights them, two thousand a night, for the Guild, and the last one is always the Great Lamp. Tonight she touches it with her pole like always, and the Great Lamp goes out. The whole plaza looks up at a dark sky.

Then the Guild Master comes down the steps himself. Corvin doesn't ask what happened. He points at Mira and says the night is her debt now. She swears she lit it the same as every night, and he takes her badge anyway, then her name off the Guild roll. By midnight she's outside the city wall, and behind her, for the first time in three hundred years, Veyra is dark.

At dawn she reaches a village with no lamps at all, where a little girl's grandfather hasn't woken in six days. Mira's pole only knows one trick, so she tries it backwards, and the old man sits up and asks if it's morning already. The lamps never burned sleep. They burned time, and her pole can give it back. By noon the whole village is at her door. And back in Veyra, Corvin opens his ledger and gives one order. Find her.

## The character sheets

Drawn first, with no reference picture. Every panel after them loads the sheet of each character in it.

**Mira** (`sheets/mira_sheet.png`, 1024x1344)

> Full-body character reference sheet of one girl standing facing the viewer on a plain pale grey background, modern anime film character design, delicate thin line art, soft cel shading with gentle gradients, soft even studio light. Mira, a seventeen-year-old lamplighter apprentice: short messy copper-red hair with a soot smudge on her left cheek, large amber eyes, freckles, a worn cobalt-blue wool coat to the knees with brass buttons and rolled sleeves, a grey scarf, brown leather gloves, dark trousers tucked into scuffed brown boots. In her right hand she holds a long slim brass lantern pole taller than herself, with a small glass lantern hanging from a hook at its top.

**Corvin** (`sheets/corvin_sheet.png`, 1024x1344)

> Full-body character reference sheet of one tall man standing facing the viewer on a plain pale grey background, modern anime film character design, delicate thin line art, soft cel shading with gentle gradients, soft even studio light. Corvin, Guild Master of the Lamplighters, about forty: long silver hair tied low at the neck, sharp pale face, narrow grey eyes, a gold-rimmed monocle on his right eye, a long black high-collared coat with two rows of small gold buttons shaped like lamp flames, white gloves, a heavy gold chain of office across his chest.

## The panels

Every panel prompt is: the reference sentence (who is in Picture 1 / Picture 2), the panel sentence below, then the style line. Same seed for every panel (1201), 4 steps, CFG 1.

Style line: *anime film still, soft painterly cel shading with gentle gradients, delicate thin line art, richly detailed painted background, cinematic warm light with soft glow and atmospheric depth, high quality modern anime movie look*

Negative prompt (does nothing at CFG 1, kept for completeness): *text, watermark, signature, extra fingers, extra limbs, two lantern poles, deformed hands*

### 01. city (1024x448, letterbox)

- Caption: In the city of Veyra, the lamps never go out.
- References: none

> Wide establishing view of a steep fantasy harbour city at golden dusk, hundreds of tall iron street lamps glowing warm yellow along winding stone streets and bridges, canals reflecting the lamps, pale peach and lavender sky, bright luminous evening light.

### 02. lamp (1024x896, medium)

- Caption: Every lamp burns one hour of someone's sleep.
- References: none

> Close view of one ornate iron street lamp, inside its glass a small swirling flame made of soft blue-white mist shaped like a sleeping face with closed eyes, warm golden dusk light around it, a canal and stone bridge softly behind.

### 03. sleeper (1024x896, medium)

- Caption: Nobody minds. Nobody even notices.
- References: none

> Inside a small bright attic bedroom at dusk, an old baker with a bald head, a white moustache and wrinkled cheeks, asleep in bed under a patchwork quilt, a thin ribbon of pale blue-white mist drifting up from his forehead and out through the open window toward a street lamp outside, warm lamplight filling the room, light airy colours.

### 04. mira intro (1024x1344, tall)

- Caption: Mira lights them. Two thousand lamps a night, for the Guild.
- References: Picture 1: Mira

> Mira, the girl from the reference, balanced on a narrow ladder against a tall street lamp, reaching up with her long brass lantern pole to touch its glass, a small spark at the pole's tip, the canal city spread below her in golden dusk light, full body, seen from slightly below.

### 05. tired (1024x1024, sliver)

- Caption: -
- References: Picture 1: Mira

> Extreme close-up of Mira's face filling the whole frame, tired half-closed amber eyes, a soot smudge on her cheek, a strand of copper hair across her forehead, warm lamplight on her skin.

### 06. counter (1024x896, medium)

- Caption: One thousand nine hundred and ninety-nine…
- References: Picture 1: Mira

> Mira walking along a stone canal bridge at dusk, her brass lantern pole resting on her shoulder, lips moving as she counts, rows of lit lamps behind her, warm golden light, medium shot from the side.

### 07. great lamp (1024x1728, splash)

- Caption: The last one is always the Great Lamp.
- References: none

> A colossal brass lamp tower in the central plaza, as tall as a cathedral, its huge glass dome full of swirling blue-white mist; far below at its base one tiny red-haired girl in a blue coat holding a long brass pole looks up, she is very small in the frame; crowds of tiny people in the plaza, bright golden dusk sky, dramatic low angle.

### 08. touch (1024x896, medium)

- Caption: -
- References: Picture 1: Mira

> Mira on a high iron gallery of the lamp tower, stretching her brass lantern pole to touch the giant glass dome, a bright spark where the tip meets the glass, the city far below in golden light, side view.

### 09. dark (1024x1344, tall)

- Caption: -
- References: none

> A black ink comic panel drawn on white paper: the colossal lamp tower going dark, its glass dome emptying as the mist spirals away upward, rendered in fine cross-hatching on pale paper, the paper left light and open so every line stays visible, one thin ribbon of glowing blue mist the only colour.

### 10. shock (1024x1024, sliver)

- Caption: -
- References: Picture 1: Mira

> Extreme close-up of Mira's face filling the whole frame, wide shocked amber eyes, mouth open, the blue glow of escaping mist reflected in her eyes, soot on her cheek.

### 11. crowd (1344x768, wide)

- Caption: -
- Speech bubble: "The Great Lamp is out!"
- References: none

> A crowded plaza at twilight drawn in ink with soft blue wash on pale paper, townspeople pointing upward and shouting, a woman in an apron with her hands to her mouth, a guard running, bright pale sky, the paper left light and open.

### 12. corvin arrives (1024x1344, tall)

- Caption: The Guild Master came himself.
- References: Picture 1: Corvin

> Corvin, the man from the reference, striding down wide marble steps toward the viewer's left, long black coat flaring, white-gloved hand on the gold chain of office, two guards in grey behind him, evening light on pale stone, full body, low angle.

### 13. monocle (1024x1024, sliver)

- Caption: -
- References: Picture 1: Corvin

> Extreme close-up of Corvin's right eye behind his gold-rimmed monocle filling the whole frame, cold narrow grey eye, the dark lamp tower reflected small in the monocle glass.

### 14. accuse (1344x768, wide)

- Caption: -
- Speech bubble: "You touched it last. The night is your debt now."
- References: Picture 1: Corvin, Picture 2: Mira

> Exactly two people in the foreground and no one else near them. On the right, Corvin in profile facing left, his gold monocle on his eye, pointing a white-gloved finger down at Mira; on the left, Mira alone, in profile facing right, clutching her brass lantern pole to her chest, looking up at him; plaza stones and a crowd of small blurred figures far behind, pale evening light.

### 15. protest (1024x896, medium)

- Caption: “I lit it the same as every night!”
- References: Picture 1: Mira

> A comic panel with no speech balloons and no text. Mira shouting with tears in her eyes, fists clenched around her brass lantern pole, leaning forward, crowd behind her, bright pale twilight light, medium shot, three-quarter view.

### 16. badge (1024x896, medium)

- Caption: He took her badge. Then he took her name off the Guild roll.
- References: Picture 1: Corvin, Picture 2: Mira

> Exactly two people in the foreground. Over-the-shoulder view from behind Mira's back, her copper hair and blue coat in the foreground, Corvin, wearing his gold monocle, ahead of her ripping a small brass guild badge from her coat with his white-gloved hand, two small blurred guards far behind, cool pale evening light.

### 17. exile (1024x448, letterbox)

- Caption: By midnight she was outside the city wall.
- References: Picture 1: Mira

> Wide view of a lone small figure, Mira, walking away along a pale dirt road outside a high city wall, her brass lantern pole over her shoulder, a vast pale moonlit field drawn in black ink cross-hatching on white paper, the paper left light and open.

### 18. road (1024x896, medium)

- Caption: That night, Veyra stayed dark for the first time in three hundred years.
- References: Picture 1: Mira

> Mira sitting on a milestone by the road with her knees drawn up, looking back at the distant city whose lamps are all dark, drawn in black ink cross-hatching on pale paper with soft blue wash, the paper left light and open.

### 19. village (1024x896, medium)

- Caption: At dawn she reached a village that had no lamps at all.
- References: Picture 1: Mira

> Mira walking into a small farming village at sunrise, thatched cottages, laundry lines, chickens, soft pink and gold morning light, light airy colours, medium wide shot.

### 20. child (1024x896, medium)

- Caption: “Grandpa hasn't woken up in six days.”
- References: Picture 1: Mira

> A small girl in a yellow dress tugging at Mira's blue coat sleeve, looking up at her with a worried face, Mira bending down toward her, cottage door behind, bright morning light, medium shot.

### 21. grandpa (1024x896, medium)

- Caption: -
- References: none

> An old farmer asleep in a narrow bed in a sunlit cottage room, very thin and pale, a faint blue-white mist rising from his forehead and thinning away to nothing toward the window, a cup of water on a stool beside him, bright morning light through the open window.

### 22. realise (1024x1024, sliver)

- Caption: -
- References: Picture 1: Mira

> Extreme close-up of Mira's face filling the whole frame, narrowed determined amber eyes, a realisation, warm morning light, soot on her cheek.

### 23. pole (1024x1344, tall)

- Caption: Her pole only knew one trick. She tried it backwards.
- References: Picture 1: Mira

> Mira kneeling beside the bed of the sleeping an old farmer with short white hair, white stubble and a grey-green shirt, holding her brass lantern pole upside down so that its small glass lantern rests just above his forehead, her eyes closed in concentration, bright sunlit cottage room, a small girl in a yellow dress watching from the doorway.

### 24. glow (1024x1728, splash)

- Caption: -
- References: Picture 1: Mira

> One single scene, not divided into frames, and Mira appears only once. A burst of warm golden light pouring out of Mira's small glass lantern down into the sleeping an old farmer with short white hair, white stubble and a grey-green shirt, ribbons of golden mist streaming from the lantern into his forehead, Mira's copper hair blown back, the whole sunlit room glowing gold, dynamic diagonal composition.

### 25. wake (1024x896, medium)

- Caption: “…Is it morning already?”
- References: none

> The old farmer sitting up in bed, eyes open, colour back in his cheeks, rubbing his eyes, the little girl in yellow throwing her arms around him, bright morning light, warm happy colours.

### 26. hands (1024x896, medium)

- Caption: The lamps never burned sleep. They burned time. And her pole could give it back.
- References: Picture 1: Mira

> Close view of Mira's brown-gloved hands holding the brass lantern pole, the small glass lantern at its top now glowing soft gold instead of blue, bright morning light, the village softly behind.

### 27. line (1344x768, wide)

- Caption: By noon, the whole village was at her door.
- References: Picture 1: Mira

> Mira appears only once, standing in the cottage doorway on the right with her brass lantern pole. A long line of villagers, all strangers, waiting outside the thatched cottage: an old woman leaning on a stick, a man carrying a sleeping boy; bright noon sunlight, light airy colours, wide shot.

### 28. office (1024x896, medium)

- Caption: In Veyra, the Guild Master was not looking for a new apprentice.
- References: Picture 1: Corvin

> Corvin standing at a tall arched window of a grand bright office, his back half turned, looking down at the dark city, a long desk covered in brass lamp parts, pale morning light filling the room, a guard in grey waiting by the door.

### 29. ledger (1024x896, medium)

- Caption: -
- References: none

> Close view of a huge open leather ledger on a desk, its pages filled with columns of tiny handwritten names and hours, one line circled in red ink, a white-gloved finger resting beside it, bright pale light.

### 30. order (1024x1344, tall)

- Caption: “The pole she carries was never hers. Find her.”
- References: Picture 1: Corvin

> Corvin turning from the window toward the viewer's left, his monocle catching a flash of light, a faint cold smile, his left arm hanging at his side, his right white-gloved hand slowly closing into a fist at chest height, bright pale light on his face, dramatic low angle, upper body.
