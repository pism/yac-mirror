package de.mpg.mpimet.yacgui.ui.dialog;

import javax.swing.JDialog;
import javax.swing.JTabbedPane;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.InterpolationTabPanel;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.MoreTabPanel;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TabPanel.OnSaveButtonClickListener;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TabPanel.WindowSizeListener;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TimestepTabPanel;
import de.mpg.mpimet.yacgui.xml.TransientCouple;

public class CouplingDialog extends JDialog implements WindowSizeListener, OnSaveButtonClickListener {
	
	private static final long serialVersionUID = 5283512859321606370L;
	
	private static final String INTERPOLATION = "Interpolation";
	private static final String TIMESTEP = "Timestep";
	private static final String MORE = "More";
	
	private InterpolationTabPanel interpolationTabPanel;
	private TimestepTabPanel timestepTabPanel;
	private MoreTabPanel moreTabPanel;
	
	private TransientCouple transientCouple;
	
	public CouplingDialog(String dialogCaption, String dialogDescription, TransientCouple transientCouple) {
		super((JDialog) null, true);
		
		this.transientCouple = transientCouple;
		
		setTitle(dialogCaption);
		
		interpolationTabPanel = new InterpolationTabPanel(this, this, dialogDescription, transientCouple);
		timestepTabPanel = new TimestepTabPanel(this, this, dialogDescription, transientCouple);
		moreTabPanel = new MoreTabPanel(this, this, dialogDescription, transientCouple);
		
		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab(INTERPOLATION, interpolationTabPanel);
		tabbedPane.addTab(TIMESTEP, timestepTabPanel);
		tabbedPane.addTab(MORE, moreTabPanel);
		setContentPane(tabbedPane);
		pack();
	}

	@Override
	public void updateWindowSize() {
		pack();
	}

	@Override
	public void onSaveButtonClick() {
		interpolationTabPanel.collectData();
		timestepTabPanel.collectData();
		moreTabPanel.collectData();
		
		GuiController.getInstance().setTransientCoupleData(transientCouple);
	}

}
