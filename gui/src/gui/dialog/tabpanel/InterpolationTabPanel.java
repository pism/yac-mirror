package gui.dialog.tabpanel;

import gui.dialog.collector.Collector;
import gui.dialog.tabpanel.InterpolationOptionPanel.InterpolationOptionListener;

import java.awt.BorderLayout;
import java.awt.Component;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import model.Connection;

import xml.Interpolation.AbstractInterpolation;

import controller.GuiController;

public class InterpolationTabPanel extends TabPanel implements
		InterpolationOptionListener {

	private static final long serialVersionUID = -7108123285574614990L;

	private static final String TITLE_INTERPOLATION = "Interpolation";

	private JPanel interpolationOptionsPanel;

	private List<InterpolationOptionPanel> interpolationOptionPanels = new ArrayList<InterpolationOptionPanel>();

	public InterpolationTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2);
		createLayout();
	}

	@Override
	protected void collect() {
		// list of all interpolations with their parameters
		// TODO
		List<AbstractInterpolation> interpolations = getInterpolations();
		GuiController.getInstance().setCouplingData(connection, interpolations);
		// GuiController.getInstance().setCouplingData(transientStandardName,
		// grid1, grid2,
		// new ArrayList<String>(selectedInterpolations.values()));
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_INTERPOLATION);

		// center
		JPanel center = createCenterPanel();

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
		pack();
	}

	private JPanel createInterpolationMethodOptionsPanel() {
		// the panel and its layout
		interpolationOptionsPanel = new JPanel();
		interpolationOptionsPanel.setLayout(new BoxLayout(
				interpolationOptionsPanel, BoxLayout.PAGE_AXIS));

		// label
		JLabel chooseLabel = new JLabel(
				"Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		interpolationOptionsPanel.add(chooseLabel);

		// provide 3 options
		addInterpolationOptionPanel(new InterpolationOptionPanel(this, 0));
		addInterpolationOptionPanel(new InterpolationOptionPanel(this, 1));
		addInterpolationOptionPanel(new InterpolationOptionPanel(this, 2));

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		interpolationOptionsPanel.add(newButton);

		return interpolationOptionsPanel;
	}

	private void addInterpolationOptionPanel(InterpolationOptionPanel panel) {
		interpolationOptionsPanel.add(panel);
		interpolationOptionPanels.add(panel);
	}

	@Override
	public void update() {
		listener.updateWindowSize();
	}

	private List<AbstractInterpolation> getInterpolations() {
		List<AbstractInterpolation> interpolations = 
				new ArrayList<AbstractInterpolation>();
		for (InterpolationOptionPanel panel : interpolationOptionPanels) {
			interpolations.add(panel.getActiveInterpolation());
		}
		return interpolations;
	}
}
