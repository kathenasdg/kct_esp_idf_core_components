# Always and Nevers

- We are aiming to create an industrial grade framework.
- Maintain naming consistency across components and applications. Good naming leads to better reading and understanding.
- Maintain the goal of creating robots, so all needs to help in this goal and the making of a simple implementation.
- No file-scope variables. Pass runtime state explicitly and keep immutable lookup tables inside their functions.
- No define macros and no void pointers.
- Each code line is a maxiumum 120 characters wide.
- Use the C language, ZSH, ESP-IDF and cmake. Seek permission prior to adding any other code language such as python.
- Never use the CNC Shield V3 or V4 and the driver module types these boards use. They are flakey and not good for
  research, let alone production.

CNC Shield V3

![CNC Shield V3](md_document_images/cnc_shield_v3.jpeg)

CNC Shield V4

![CNC Shield V4](md_document_images/cnc_shield_v4.jpeg)
