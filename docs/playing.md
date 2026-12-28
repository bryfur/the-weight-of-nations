# How it is played

    out/ww2                     # needs the map data in ~/ww2-data, or --data DIR

| Input | Does |
|---|---|
| The row of buttons at top left | Every page: menu, army, air, navy, production, recruitment, supply, trade, research, diplomacy, intelligence, government; at a battle its orders and the way back. Bottom right: supply, country colours, plans, papers. The pointer says the key |
| Wheel | Zoom towards the pointer |
| Right drag, WASD, arrows | Move the map; Shift is faster |
| Middle drag, Q and E (held), R and F | Turn and tilt |
| E (tapped) | Production |
| Home, C | To the front, and again to all of Europe; to the units selected |
| Space, 1 to 4, + and - | Pause; your speed. Below 20 km it is the field's (1, 3, 10 or 60 times real time), above 30 km the map's (a day in 2 minutes, 30, 10 or 5 seconds); each is remembered. Looking closely slows the clock, and it says so |
| K | Lock the clock at your speed, however close you look |
| Left click, left drag, double click | Select a company, all in a box, a battalion; Shift adds or takes out |
| Ctrl and Shift with 1 to 9 | Make a control group; select it |
| Right click | Move there, or attack an enemy there; with Ctrl attack in any case |
| M, T, H, B | Move and attack (then either mouse button on the target), hold here, fall back |
| Z | With armies in hand, on the map of the war: click a border or a front, or draw along it: they hold it from then on, wherever it moves, in peace too. Without armies: back to where one was; Shift+Z always |
| X, C | With armies in hand, on the map of the war: paint a goal line or an arrow (out of a front they hold, part of them keeps it; how hard and when is on the slip, and Stop); paint a line to hold; drawn along the front it is the front, as with Z. Either button. Shift keeps the tool |
| Ctrl+Z | Take back the last stroke | 
| Return | Send what is in pencil, for all armies in hand (the button says Start) |
| L | Give the companies back to their battalion; until then it leaves them alone |
| Return, Delete | Approve the battalion's changed orders; strike out the chosen line |
| O, Tab | The other battalions' plans: faint, full, none; the papers around the map: on or off |
| G, Z | Go to what the last call spoke of; back to where one was |
| N | Run on to the next event. In the field an hour at most. On the map the days go by until something needs you: a month at most, a day while a front of yours moves; any key or click stops them |
| Ctrl+Shift+S or Command+Shift+S in a browser | Download the newest completed save, including autosaves. Save first to capture the current position. |
| P, F1, F11 | Country colours, timings, full screen |
| Ctrl+M; V | All sound off and on; the music alone |
| Esc | Step back: the tool in hand, a changed plan, the selection, the battle; then the menu, where Q leaves |

From above, the same keys command divisions, corps, armies and army groups: M and T with a click, H, L back to the
staff above, Return signs a changed directive. The flag beside the name of your country lists the others.

Wars are saved in the system's place for such files (`~/.local/share/ww2/saves`), or where `WW2_SAVES` says: by hand
from the menu, by itself every morning at 05:00 and on leaving.

Above about 100 km, or away from the battle, the papers are the war's: the armies, the war diary, losses, the morning report.
There a click takes a division or a headquarters, a second click the next of a stack, a double click all of it, and a right click
sends the divisions chosen somewhere. F6 shows supply. Click **Supply** in an attack draft to toggle the same overlay while keeping the draft open.

## Direct control in battle

Zoom over the battlefield to enter close combat. If the camera is near a
battle but outside its bounds, click **Go to troops**. The dashed amber
line marks the limit of ground orders. Clicking beyond it keeps your
targeting tool active so you can try again.

Select a company and right-click the ground to move. Right-click an enemy to
engage it. A company may fire from its current position or seek a firing position.
To push through contact, use **T** and click the ground, or **Ctrl + right-click**
the ground. A regular move can stop short of enemies. Blue dashed routes show
movement and solid red routes show assaults. **Esc** cancels targeting.

Use **J** and click for **Attack move**. The company stops to fire on contact
and resumes when clear. Its route is green. Aim an order to check distance,
cover and line of sight from the first selected company.

Hold **Shift** while issuing orders to append up to 12 waypoints.
Shift-clicking an enemy with the attack tool queues an assault on its
current location. **Backspace** removes the last queued waypoint.
On the **Field** overview, click to look or right-click to order.

**Command** puts you in charge of planning. **Assist** lets staff plan while
keeping your direct orders. **Observe** releases your companies and clears
their routes. Selecting troops again switches you to Assist.

Orders without Shift replace the previous route immediately. If paused, press **Space** to
see troops move. Pinned companies wait until they recover. **H** holds the
current position and **L** returns control to the battalion. A single company
moves to the point you choose. Groups spread out and infantry may take nearby
cover. The wheel now brings the camera as close as 40 metres.

A battalion's orders open when all of it is selected. Its start line, the end of that line and its objective can be dragged;
times change with the buttons or the wheel. Nothing is sent until it is approved, and then it takes time to arrive.
A line can wait for something instead of a time: an enemy seen near a place, another battalion's success or failure.
With an artillery battalion selected, the same slip is the fire plan: shells and smoke, by place and time.
The watch on the war diary opens the list of events that slow or stop the clock.


## Factory and training sites

In **Production → Build**, select a factory type and **Choose on map**.
For a new division, select its type in **Recruitment** and use the same button.
Choose a pin or a town from the list. The wheel zooms the map or scrolls the list.
**Fit map** brings all sites back into view. Confirm the site to return to the draft,
then select **Build** or **Raise** to commit resources. Escape cancels the site change.

The list uses up to 24 eligible home towns behind the front. While the ministry
is open, it remembers your factory and training choices separately, even if you
change the type of factory or division.

Click a queued factory or division to centre the supply map on its town.
You can also open the supply map with **F6**. Hover over a marker for progress,
or click it to open Production or Recruitment. The town is preselected if it is
still eligible. Where both activities share a town, training appears on the left
and industry on the right.

If a factory town falls, uncommitted construction stops and
installed capacity stays offline until friendly control returns. New divisions
assemble near their training town or fall back to the capital if necessary.

## Headquarters

Open **Army → HQ**. The briefing puts papers in deadline order, then shows opening tasks,
national aims, operations and armies at risk. Select a row to answer a question, open the
relevant page or locate a formation. The last five dispatches from the past day are at the bottom.

- **Orders** lists requests, unassigned divisions and current instructions.
- **Operations** groups attacks signed together. Select armies, press **X** and draw an
  attack. To combine separate drafts, choose **Select drafts** and review the forces,
  timing and loss limits on the map before signing. Each operation gets a codename.
  Select an army to change its orders, or select the active group together. A target
  counts as secured when your side holds it, even if another army got there first.
  HQ keeps active operations and the last twelve signatures in the campaign save.
- **Staff** lets you hand off reinforcement assignments and battle command. Giving
  staff the initiative also ends standing staff courses and assigns the reserve.
  Direct orders still apply. Minor powers off the map joining someone else's war
  go to the diary by default. Select **Foreign wars** to restore full alerts.
  You can also return a single air command, fleet or squadron to its staff.
  **Research teams → Hand back** returns the teams to the ministries. Work already
  under way continues on their schedule.

**Staff → War economy** lets you choose one priority for steel and factory space.
Compare the current steel share with the estimate beside it. Prioritizing tanks
can slow aircraft construction. Actual deliveries also depend on stocks, orders
and factory capacity. Select another programme to switch or **Restore plan** to
return to the national plan.

Below that, check how many units are short of supplies on each front. Giving
a front priority raises its weight by a third when several fronts compete for
scarce supplies. You can prioritize multiple fronts, but raising every weight
equally gives none an advantage. These choices survive a save and reload.

**Run to next decision** skips routine order receipts and the daily pause on a moving
front. It still stops for threats, urgent questions and enabled alerts, with a limit of
31 days. Click or press a key to interrupt it. **N** retains the daily limit on moving fronts.

### Reading an operation

For a joint attack, select the first army and Shift-click the others. Press **X** and
draw the line you want them to reach. Before pressing **Start**, check the staff card.
Supply shows the attacking formations' current demand in tonnes per day and their average
stock level. The estimate uses reported opposition. When enemy strength is unknown, the
card gives an unopposed march time. Scout the route before relying on it.

The blue label beside the objective shows the operation name and number of assignments
secured. Red indicates that at least one army has stopped. Open **Army → HQ → Operations**
to review the obstacle or select the armies together. The report keeps the first deadline
and expected losses once the staff assigns forces. Changing orders can end an assignment
without taking its objective.

An after-action report records elapsed time since signing, losses, objectives secured and
the last reported setback for each army. Select a finished assignment to revisit its target.
An older save can lack forecasts and finishing times for past attacks.

### Quiet fronts

Routine duties continue without a prompt. **Army → Quiet fronts** lets you change
duties or plan a raid. The count shows armies needing rest. To receive reminders
when troops are worn out or a task is finished, select **HQ → Staff → Quiet fronts**.
These reminders appear at most once every two weeks. Reports of weak spots in enemy lines
appear in **HQ → Fronts**. Urgent intelligence still
interrupts the clock.

### Reports from the front

Open **Army → HQ → Fronts** to answer field commanders or review a General Staff
proposal. The list shows which formations would move by rail and their destinations.
Select **Send by rail** to approve the whole proposal once. Units that become
unavailable before departure stay behind.

The patrol watch keeps six days of reports, including reports you already read.
Repeated warnings from the same command share a row. A warning is an estimate,
and a reported buildup can be a false alarm. Select a report to see the location
and the full message. On a quiet front you can order the army to dig in or patrol.
A reported gap can open a raid plan for review.

Allied coordination shows available requests for an offensive, outstanding
requests and recent replies. The weekly summary counts each town once according
to its latest reported change of hands. Select a headline to read it.
