# Order the SidPico board (rev D) from PCBWay

These are instructions for an agent with web access. They are complete: you need only this file, the three order files and the preview image listed below.

## Your task

Get 5 bare boards made by PCBWay, with some or all of them assembled as **turnkey** (PCBWay buys the parts). Take the order as far as the final price, then **stop and get the owner's approval before paying**.

## Fill in first (owner)

| Item | Value |
|---|---|
| Maximum total, including shipping and import tax | ________ |
| Bare boards | 5 |
| Boards to assemble | 2 |
| Delivery name, address and phone | give privately, or use the address saved in the PCBWay account |
| Shipping preference | cheapest tracked |
| PCBWay account | owner signs in |

If any value is missing, ask the owner. Don't guess.

## Rules

1. Don't pay, or click anything that commits money, until the owner has approved the final total in writing.
2. Don't enter or store the owner's password or card details. Ask the owner to sign in and pay.
3. Don't accept a changed part, file or board setting unless this document allows it.
4. Never edit the order files. If PCBWay wants a file changed, report it to the owner.
5. Give PCBWay only what the order needs. Don't publish the design or tick any "share this project" option.
6. If the website differs from this document, choose the option with the same meaning. If none matches, ask.

## Files

| File | Upload as |
|---|---|
| `fab/sidpico-gerbers.zip` | Gerber file. Upload it zipped; it includes the drill files |
| `fab/sidpico-parts-list.csv` | BOM / parts list |
| `fab/sidpico-placement.csv` | Centroid / pick-and-place file |
| `images/board-3d-top.png` | Reference only. It shows a Pico and a SID plugged in, and two red jumper shunts fitted. PCBWay must not fit any of those as pictured |

Check the files before uploading (SHA-256):

    053fd62624131441a6b13b6d31434aaafc42f607134d7f317dcb1b9d7cdbcb3e  sidpico-gerbers.zip
    e5a551cb14435fa32a407763a994b64d10010b7ef8d0f4bc39dab72856f7034b  sidpico-parts-list.csv
    3461b7d2a6ff42a65a7b24435739fda2fb564f43983262f99a63026b48a41c68  sidpico-placement.csv

If a checksum differs, stop: you may have an older revision. Don't order rev B or rev C. The back of the correct board reads **REV D**.

## Step 1: bare board settings

Go to https://www.pcbway.com, have the owner sign in, and start a standard PCB quote.

| Setting | Value |
|---|---|
| Board type | Single pieces |
| Size | 86 x 66 mm |
| Quantity | 5 |
| Layers | 2 |
| Material | FR-4, standard Tg |
| Thickness | 1.6 mm |
| Min track / spacing | 6/6 mil (the design uses 0.25 mm tracks and at least 0.2 mm spacing) |
| Min hole size | 0.3 mm (the smallest hole is 0.4 mm) |
| Solder mask | Green |
| Silkscreen | White |
| Surface finish | Lead-free HASL. ENIG is fine if it costs about the same |
| Via process | Tenting vias |
| Finished copper | 1 oz |
| Gold fingers, castellated holes, impedance control, edge plating, countersinks | None / No |
| Remove the product number printed on the board | Yes if free, otherwise leave as standard |

## Step 2: assembly settings

Turn on the assembly service in the same order, or place an assembly order linked to the bare board order number.

| Setting | Value |
|---|---|
| Supply mode | Turnkey (PCBWay supplies the parts) |
| Assembly side | Top only |
| Quantity to assemble | 2. If the minimum is higher, ask the owner |
| Unique parts | 23 |
| SMT parts / pads per board | 32 parts / 101 pads |
| Through-hole parts / holes per board | 7 parts / 76 holes |
| BGA or QFN | None |
| Accept substitute parts | No. Ask first |
| Firmware loading, functional test, conformal coating | No |
| Stencil supplied to customer | No |

The part and pad counts are for the quote. If PCBWay counts slightly differently, use their count.

## Step 3: notes to paste into the order

> 1. DO NOT supply or fit the Raspberry Pi Pico (A1) or the SID chip (U1). Fit their SOCKETS only: two 1x20 female headers for A1 and one 28-pin DIP socket for U1.
> 2. DO NOT fit J2 or R11. Leave the three J2 holes and the two R11 pads empty. TP1-TP5 are bare test pads, not parts.
> 3. Through-hole parts (A1 sockets, U1 socket, JP1-JP4) are in the BOM but not in the centroid file, on purpose.
> 4. Put each jumper shunt on ONE pin only of JP1-JP4. Do not bridge any jumper.
> 5. Use no-clean flux. Do not wash U4 (Traco TMR 1-0513SM).
> 6. The barrel of audio jack J1 overhangs the top board edge by about 2 mm on purpose. If you add rails, keep them clear of it.
> 7. Do not substitute any part without written approval.
> 8. Please send clear photos of the top side of the first assembled board, and wait for approval before shipping.

Upload the three files, submit the order for review, and wait. The first price is an estimate. PCBWay normally adds the parts cost after its engineers have checked the files.

## Step 4: answer PCBWay's questions

| Question | Answer |
|---|---|
| Designators in the BOM are missing from the centroid file | Correct. They are through-hole parts or parts not to be fitted |
| A1 or U1 appears twice in the BOM | One line is the socket (fit it). The other is the module or chip (do not fit it) |
| Quantity 0 lines | Do not buy or fit |
| Placement origin and units | Bottom-left corner of the board, X right, Y up, millimetres, viewed from the top |
| No copper near U4, the mounting holes and one end of the Pico | Intentional. Don't add copper |
| Is there a pin 1 mark? | Yes, on the silkscreen. See the table below |
| Add breakaway rails or tooling holes | Allowed, if they come off cleanly |
| Fiducials | Three on the top side: FID1, FID2, FID3 |
| Round bare pads marked 5V, VDD, GND, AUD and CLK | Test points. No parts go there |
| Add tear-drops or a small mask adjustment | Allowed |
| Move, widen or delete tracks, or change hole sizes | Not allowed. Ask the owner |
| Anything else technical | Send the exact question to the owner |

### Checking part direction

View the board from the top, with the audio jack (J1) and the USB marking along the top edge.

| Part | Correct position |
|---|---|
| U4 (large converter, lower left) | Pin 1 at its top-left |
| U5 (8-pin chip, bottom) | Pin 1 at its top-left |
| Q1 (3-pin transistor) | Two pins on the left, one on the right |
| J1 (audio jack) | Plug opening facing out over the top edge |
| U1 socket | Notch towards the top edge |
| Resistors, capacitors, RN1 to RN4 and D1 | Either way round is fine |

If the preview or a photo disagrees, report it and don't approve.

### Substitute parts

PCBWay must ask before changing anything. You may approve these without asking the owner:

| Parts | Acceptable substitute |
|---|---|
| R1 to R10 | Same value, 1 %, 0805 |
| RN1 to RN4 | Four **isolated** 330 ohm resistors, 5 % or better, 0603 x 4 convex (0.8 mm pitch). Bussed types are not acceptable |
| D1 | 5 V **bidirectional** ESD diode, SOD-323 |
| C1, C2 | 470 pF, 50 V or more, 5 % or better, **C0G/NP0 only**, 0805 |
| C6, C10, C13 | 100 nF, 50 V or more, X7R, 0805 |
| C5, C9, C11, C12, C14, C15 | 10 uF, 25 V or more, X7R or X5R, 1206 |
| Jumper pins and shunts | Any standard 2.54 mm equivalent |

Ask the owner about everything else, above all these:

- **U4, J1:** the exact part is needed.
- **C3, C4:** must be 22 nF C0G/NP0, 0805. X7R is not acceptable.
- **U5, Q1:** pinouts can vary between makers.
- **Sockets for A1 and U1:** size and height matter.

If a part is out of stock, report the part, the lead time and PCBWay's suggestion.

## Step 5: get approval before paying

When the review is finished, send the owner this and wait for a clear yes:

    PCBWay order ready for approval
    Order number(s):
    Bare boards:            qty        price
    Assembly labour:        qty        price
    Parts:                             price
    Shipping (method, days):           price
    Tax / duty (included or extra):
    TOTAL and currency:
    Within the maximum total? yes / no
    Build time and estimated delivery date:
    Parts substituted:
    Open questions from PCBWay:
    Settings that differ from ORDERING.md:

If the total is over the maximum, don't proceed. Offer options such as fewer assembled boards or slower shipping, with prices.

After a yes, ask the owner to complete the payment.

## Step 6: after payment

1. Save the order confirmation, invoice and order numbers for the owner.
2. Watch for PCBWay messages. Production can pause until they are answered.
3. When the photos arrive, check them against "Checking part direction". Also check that J2 and R11 are empty, no Pico or SID is fitted, and no shunt bridges two pins. Send the photos and your findings to the owner, who gives the approval to ship.
4. Send the owner the tracking number.

## Tell the owner

- This design has passed software checks but has never been built. The first boards are prototypes.
- The owner still needs a Pico W or Pico 2 W with header pins, a SID chip, a USB cable and a 3.5 mm audio cable.
- Before fitting a SID, follow the jumper and voltage checks in `README.md`.
