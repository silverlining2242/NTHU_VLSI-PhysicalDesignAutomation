# PDA HW1 - P&R Tools
112078502 楊婷婷

In this homework, you will use Cadence Innovus to complete the Place and Route (P&R) flow for a given synthesized standard-cell design. This assignment aims to familiarize you with Innovus and the P&R process. Additionally, you are encouraged to optimize timing, chip area, and wire length. The quality of your optimization will affect your score, so strive for the best performance in all metrics.

Requirements refer to CS6135_HW1_spec.pdf

# 1. Different Configurations
(at least 5, explain the observation of the experiment )
![image](../images/hw1_1.png)

Modify one variable at a time with the others remaining unchanged.
Experiment Observation: (details refer to the second part)
* Chip Area are solely affected by the Core Utilization. With higher value, the denser
the cells are placed, result in smaller chip area.
* Slack are affected by both, but mainly by the clock period.
* WL are affected by both but mainly by the core utilization.

# 2. Explain how the adjustments of the clock period and the core utilization affect the metrics metrics: DRC violations, slack, chip area, wire length

metrics: DRC violations, slack, chip area, wire length

## 2.1.  Impact of core utilization:
With core utilization increasing, denser placement results in smaller chip area and shorter WL. It is the major influence of chip area and WL, without sacrificing the slack. However, the higher of the core utilization, the less area left for routing (e.g 0.8 core value, means 0.8 for placement, 0.2 for routing space). With the less routing space, it may create violations, such as metal short due to congestions.
<img src="../images/hw1_21.png" width="500">

## 2.2 Impact of clock period:
It affects the slack significantly. If clock period is too short, it will cause the slack violation. In the experiment, adjustment of clock does not affect the chip area (it mainly affects by the placement).

It slightly affects the WL. Decreasing the clock period (increasing frequency)generally requires reducing clock skew and propagation delay, which can sometimes necessitate increasing wirelength to achieve a more balanced clock distribution.

# 3. Explain the purpose of inserting well tap cell

* Purpose and Attributes of Well tap cell: 
Well tap cells are used to prevent the latchup issue in the CMOS design, through connecting the nwell to VDD and p-substrate to VSS. Well tap cells have no logical functions, but only provide taping to nwell and p-substrate without input and output pins.
<img src="../images/hw1_3-1.png" width="500">

* Stage: inserting well tap cell are after the macro placement and power rail creatio (pre-placement stage)
* Rule: The maximum distance between the well tap cells must be as the DRC rule of that particular technology library.
* Innovus GUI display:
    - before adding well taps and track v.s after
    <img src="../images/hw1_3-2.png" width="800">
    - Well tap display / track display
    <img src="../images/hw1_3-3.png" width="800">

Reference:
https://teamvlsi.com/2020/08/well-tap-cell-in-asic-design.html?amp=1
https://teamvlsi.com/2020/05/latch-up-prevention-in-cmos-design.html?amp=1


# 4. Show the configuration from your best results

Requirement: non-negative slack and zero DRC violations
Strategies:
* Use the guide from the HW spec:
    - for solving timing violation
    ```
    innovus> setAnalysisMode -analysisType onChipVariation
    innovus>optDesign -postRoute
    ```
    - for solving DRC
    ```
    innovus> ecoRoute -fix_drc
    ```
* Confuration adjustment:
    - find the smallest clock period that can make the slack approximate to zero (no slack
    violations)
    - find the largest core utilization that will have zero DRC violations. (Start with the utilization that has DRC and then decrease to approach the zero DRC violation)

* Final Configuration:
![image](../images/hw1_4.png)

* The values can refer to the (output files)
1. Clock period (sha256.sdc)
2. Slack time (timing.rpt)
3. Total area of chip (summary.rpt)
4. Total wire length (summary.rpt) 
5. DRC violations (drc.rpt)

# 5. Show the final chip layout of your best results
![image](../images/hw1_5-1.png)
![image](../images/hw1_5-2.png)
<img src="../images/hw1_5-3.png" width="500">